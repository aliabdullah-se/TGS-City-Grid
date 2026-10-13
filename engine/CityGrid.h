#pragma once
#include <string>
#include <fstream>
#include "Junction.h"
#include "Incident.h"
#include "AVL.h"
#include "BST.h"
#include "HashMap.h"
#include "MaxHeap.h"

class CityGrid {
private:
    // Junctions live by value in the balanced tree, so callers can insert a temporary record
    // from either input path.
    AVL<int, Junction> junctions;
    // The BST owns incident records. The hash index and priority queue borrow those pointers.
    BST<int, Incident> incidents;
    HashMap<int, Incident> incidentIndex;
    MaxHeap<Incident*> pending;

    static std::string trim(const std::string& text);
    static bool blank(const std::string& text);
    // The caller supplies room for needed strings. The returned flag describes the shape of
    // the row before field validation.
    static bool fields(const std::string& line, int needed,
                       std::string result[]);
    static bool number(const std::string& text, int minimum,
                       int maximum, int& result);
    static bool junctionType(const std::string& text);
    static bool incidentCategory(const std::string& text);

    void loadJunctions(std::ifstream& input,
                       const std::string& filename);
    void loadIncidents(std::ifstream& input,
                       const std::string& filename);

    void executeScript(std::ifstream& input);
    void executeCommand(const std::string& line,
                        int lineNumber);

    static void printJunction(const Junction& junction);
    static void printIncident(const Incident& incident);
    void closeIncident(int id);

public:
    // False means an input file could not be opened. Per-command diagnostics are printed during the run.
    bool run(const std::string& junctionPath,
             const std::string& incidentPath,
             const std::string& scriptPath);
};
