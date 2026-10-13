#include "CityGrid.h"
#include <iostream>

std::string CityGrid::trim(const std::string& text) {
    std::string::size_type first = text.find_first_not_of(" \t");

    // An all-whitespace name has no endpoints. Handle it before subtracting string positions.
    if (first == std::string::npos)
        return "";

    std::string::size_type last = text.find_last_not_of(" \t");

    // Both endpoints are inclusive, so a single nonblank character contributes one to the
    // length.
    return text.substr(first, last - first + 1);
}

bool CityGrid::blank(const std::string& text) {
    // Blank records and padded field values use the same whitespace rules so both loaders
    // agree on what counts as empty.
    return trim(text).empty();
}

bool CityGrid::fields(const std::string& line, int needed, std::string result[]) {
    std::string::size_type start = 0;
    int count = 0;

    // Treat the end of the line as a delimiter so the last field is captured.
    for (std::string::size_type i = 0; i <= line.size(); ++i) {

        if (i == line.size() || line[i] == '|') {
            // A trailing separator can create an extra field. Guard the output array before
            // writing it.
            if (count >= needed)
                return false;

            // Adjacent separators produce a zero-length field. Keeping its slot
            // prevents later values from sliding into the wrong columns.
            result[count++] = trim(line.substr(start, i - start));

            start = i + 1;
        }
    }

    // A short row may already have filled part of the array. Callers must ignore every output
    // field on failure.
    return count == needed;
}

bool CityGrid::number(const std::string& text, int minimum, int maximum, int& result) {
    // At most nine decimal digits fit the parser's assignment range before field-specific checks.
    if (text.empty() || text.size() > 9)
        return false;

    int value = 0;

    for (std::string::size_type i = 0; i < text.size(); ++i) {

        // Signs and internal spaces fail here even if a general integer conversion would
        // accept a prefix.
        if (text[i] < '0' || text[i] > '9')
            return false;

        // Accumulate in base ten even for zero-padded IDs so 007 and 7 resolve to the same
        // key.
        value = value * 10 + (text[i] - '0');
    }

    if (value < minimum || value > maximum)
        return false;

    // Commit the value only after both syntax and range checks pass.
    // A failed conversion leaves the caller's previous result untouched.
    result = value;
    return true;
}

bool CityGrid::junctionType(const std::string& text) {
    // Junction codes are case-sensitive. Field trimming removes padding but leaves lowercase
    // letters unchanged.
    return text == "HOSPITAL" || text == "FIRE" || text == "POLICE" || text == "DEPOT" ||
           text == "PLAIN";
}

bool CityGrid::incidentCategory(const std::string& text) {
    return text == "MEDICAL" || text == "FIRE" || text == "CRIME";
}

void CityGrid::loadJunctions(std::ifstream& input, const std::string& filename) {

    std::string line;
    int lineNumber = 0;
    int accepted = 0;
    int rejected = 0;

    while (std::getline(input, line)) {
        ++lineNumber;

        // Remove Windows carriage return.
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        // Blank lines consume a physical line number but do not contribute to either load
        // total.
        if (blank(line))
            continue;

        std::string part[3];
        int id = 0;
        std::string reason;

        // Stop at the first invalid field so a malformed row produces one diagnostic and one
        // rejection.
        if (!fields(line, 3, part))
            reason = "wrong field count";
        else if (!number(part[0], 1, 999999999, id))
            reason = "invalid junction ID";
        else if (part[1].empty())
            reason = "empty name";
        else if (!junctionType(part[2]))
            reason = "invalid type";
        // Reject an existing key after parsing its numeric value so the first accepted
        // junction keeps its name and type.
        else if (junctions.find(id) != nullptr)
            reason = "duplicate junction ID";

        if (!reason.empty()) {
            std::cout << "ERROR " << filename << ':' << lineNumber << ": " << reason << '\n';

            ++rejected;
            continue;
        }

        Junction junction;
        junction.id = id;
        junction.name = part[1];
        junction.type = part[2];

        junctions.insert(id, junction);
        ++accepted;
    }

    std::cout << "LOAD " << filename << ": " << accepted << " accepted, " << rejected
              << " rejected\n";
}

void CityGrid::loadIncidents(std::ifstream& input, const std::string& filename) {

    std::string line;
    int lineNumber = 0;
    int accepted = 0;
    int rejected = 0;

    while (std::getline(input, line)) {
        ++lineNumber;

        // getline can leave a carriage return attached to the timestamp on Windows-formatted
        // input.
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        if (blank(line))
            continue;

        std::string part[5];
        int id = 0;
        int junctionId = 0;
        int severity = 0;
        int timestamp = 0;
        std::string reason;

        // Field errors take precedence over lookup failures. A duplicate ID is reported before
        // a missing junction.
        if (!fields(line, 5, part))
            reason = "wrong field count";
        else if (!number(part[0], 1, 999999999, id))
            reason = "invalid incident ID";
        else if (!number(part[1], 1, 999999999, junctionId))
            reason = "invalid junction ID";
        else if (!incidentCategory(part[2]))
            reason = "invalid category";
        else if (!number(part[3], 1, 5, severity))
            reason = "invalid severity";
        else if (!number(part[4], 0, 999999999, timestamp))
            reason = "invalid timestamp";
        else if (incidentIndex.find(id) != nullptr)
            reason = "duplicate incident ID";
        else if (junctions.find(junctionId) == nullptr)
            reason = "junction " + std::to_string(junctionId) + " not found";

        if (!reason.empty()) {
            std::cout << "ERROR " << filename << ':' << lineNumber << ": " << reason << '\n';

            ++rejected;
            continue;
        }

        // Allocate only after both index checks pass. Rejected rows leave neither a record nor
        // an index entry.
        Incident* incident = new Incident;

        incident->id = id;
        incident->junctionId = junctionId;
        incident->category = part[2];
        incident->severity = severity;
        incident->timestamp = timestamp;
        // Loading an incident makes it searchable immediately. It joins the priority queue
        // only after a REQUEST command.
        incident->status = "REPORTED";

        // BST owns the Incident object.
        incidents.insert(id, incident);

        // HashMap stores the same pointer.
        incidentIndex.insert(id, incident);

        ++accepted;
    }

    std::cout << "LOAD " << filename << ": " << accepted << " accepted, " << rejected
              << " rejected\n";
}

bool CityGrid::run(const std::string& junctionPath, const std::string& incidentPath,
                   const std::string& scriptPath) {

    // Open all streams before inserting anything so a missing script leaves the indexes
    // untouched.
    std::ifstream junctionFile(junctionPath);

    if (!junctionFile) {
        std::cout << "FATAL: cannot open " << junctionPath << '\n';
        return false;
    }

    std::ifstream incidentFile(incidentPath);

    if (!incidentFile) {
        std::cout << "FATAL: cannot open " << incidentPath << '\n';
        return false;
    }

    std::ifstream scriptFile(scriptPath);

    if (!scriptFile) {
        std::cout << "FATAL: cannot open " << scriptPath << '\n';
        return false;
    }

    // Incidents can reference only accepted junctions, so load the directory before resolving
    // any incident IDs.
    loadJunctions(junctionFile, junctionPath);
    loadIncidents(incidentFile, incidentPath);

    // Row-level errors allow the script to run against the accepted subset of both input
    // files.
    executeScript(scriptFile);
    return true;
}
