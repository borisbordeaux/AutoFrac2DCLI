#include <iostream>
#include <fstream>
#include "fractal/face.h"
#include "fractal/structure.h"
#include "fractal/structureprinter.h"
#include "utils/point2d.h"
#include "utils/utils.h"

enum Mode {
    FACE,
    CONSTRAINT,
    COORD
};

bool optionExists(int argc, char* argv[], std::string const& option) {
    bool res = false;
    for (int i = 1; i < argc; i++) {
        if (argv[i] == option) {
            res = true;
        }
    }
    return res;
}

std::string getCmdOption(int argc, char* argv[], std::string const& option) {
    std::string res;
    for (int i = 1; i < argc - 1; i++) {
        if (argv[i] == option) {
            res = argv[i + 1];
        }
    }
    return res;
}

void printHelp() {
    std::cout << "usage: ./AutoFrac2DCli [-a] [-c N] [-b N] filename" << std::endl;
    std::cout << "\tfilename\t\t path to the input file" << std::endl;
    std::cout << "\t-a      \t\t automatic position of intern control points" << std::endl;
    std::cout << "\t-c N    \t\t number of control points of Cantor edges (2 <= N <= 4), default is 2" << std::endl;
    std::cout << "\t-b N    \t\t number of control points of Bezier edges (2 <= N <= 4), default is 3" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string filename = argv[argc - 1];
    bool autoCoord = optionExists(argc, argv, "-a");
    bool definedCantor = optionExists(argc, argv, "-c");
    bool definedBezier = optionExists(argc, argv, "-b");
    std::string nbControlPointsCantor = definedCantor ? getCmdOption(argc, argv, "-c") : "2";
    std::string nbControlPointsBezier = definedBezier ? getCmdOption(argc, argv, "-b") : "3";

    int expectedParams = 1 + (autoCoord ? 1 : 0) + (definedCantor ? 2 : 0) + (definedBezier ? 2 : 0) + 1;

    if (expectedParams != argc) {
        printHelp();
        return 1;
    }

    frac::CantorType cantorType = frac::CantorType::Linear_Cantor;
    if (nbControlPointsCantor == "3") {
        cantorType = frac::CantorType::Quadratic_Cantor;
        std::cout << "Quadratic Cantor, ";
    } else if (nbControlPointsCantor == "4") {
        cantorType = frac::CantorType::Cubic_Cantor;
        std::cout << "Cubic Cantor, ";
    } else {
        std::cout << "Linear Cantor, ";
    }

    frac::BezierType bezierType = frac::BezierType::Quadratic_Bezier;
    if (nbControlPointsBezier == "2") {
        bezierType = frac::BezierType::Linear_Bezier;
        std::cout << "Linear Bezier, ";
    } else if (nbControlPointsBezier == "4") {
        bezierType = frac::BezierType::Cubic_Bezier;
        std::cout << "Cubic Bezier, ";
    } else {
        std::cout << "Quadratic Bezier, ";
    }

    if (autoCoord) {
        std::cout << "Intern points auto, ";
    } else {
        std::cout << "Intern points not auto, ";
    }

    std::cout << "File is " << filename << std::endl;

    std::vector<frac::Face> faces;
    std::vector<frac::Adjacency> constraints;
    std::vector<frac::Point2D> readCoords;
    std::vector<std::vector<frac::Point2D>> coords;

    Mode mode = FACE;

    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        if (line.at(0) == 'f') {
            mode = FACE;
            continue;
        }
        if (line.at(0) == 'c') {
            mode = CONSTRAINT;
            continue;
        }
        if (line.at(0) == 'p') {
            mode = COORD;
            continue;
        }
        if (line.at(0) == '#') {
            continue;
        }

        switch (mode) {
            case FACE:
                faces.emplace_back(frac::Face::fromStr(line));
                break;
            case CONSTRAINT:
                constraints.emplace_back(frac::Adjacency::fromStr(line));
                break;
            case COORD:
                std::vector<std::string> words = frac::utils::split(line, " ");
                readCoords.emplace_back(std::stof(words[0]), std::stof(words[1]));
                break;
        }
    }

    for (frac::Face const& f: faces) {
        std::cout << f.name() << std::endl;
    }

    frac::Structure structure(faces, bezierType, cantorType);
    for (frac::Adjacency const& adj: constraints) {
        structure.addAdjacency(adj);
    }

    // fill coordinates
    std::size_t currentReadCoord = 0;
    for (std::size_t i = 0; i < faces.size(); i++) {
        coords.emplace_back();
        for (std::size_t j = 0; j < faces[i].constData().size(); j++) {
            coords[i].emplace_back(readCoords[currentReadCoord]);
            currentReadCoord++;
            std::size_t nbInternCtrlPts = faces[i][j].nbInternControlPoints(bezierType, cantorType);
            for (std::size_t nb = 0; nb < nbInternCtrlPts; nb++) {
                if (autoCoord) {
                    coords[i].emplace_back(); // emplace default coord for intern control point, will be better placed after
                } else {
                    coords[i].emplace_back(readCoords[currentReadCoord]);
                    currentReadCoord++;
                }
            }
        }
    }

    // fill intern control points coordinates
    if (autoCoord) {
        for (std::size_t i = 0; i < faces.size(); i++) {
            int nbCtrlPts = static_cast<int>(coords[i].size());
            bool firstInternCP = true;
            for (int j = 0; j < static_cast<int>(coords[i].size()); j++) {
                if (structure.isInternControlPoint(j, i)) {
                    std::pair<std::size_t, std::size_t> indices = faces[i].indexControlPointOfEdge(j, bezierType, cantorType);
                    std::size_t indexEdge = indices.second;
                    std::vector<std::size_t> controlPointsOfEdge = faces[i].controlPointIndices(indexEdge, bezierType, cantorType, false);
                    if (controlPointsOfEdge.size() == 4) {
                        if (firstInternCP) {
                            frac::Point2D P0 = coords[i][j - 1];
                            frac::Point2D P1 = coords[i][(j + 2) % nbCtrlPts];
                            frac::Point2D c = frac::utils::coordOfPointOnLineAt(1.f / 3.f, P0, P1);
                            coords[i][j] = c;
                            firstInternCP = false;
                        } else {
                            frac::Point2D P0 = coords[i][j - 2];
                            frac::Point2D P1 = coords[i][(j + 1) % nbCtrlPts];
                            frac::Point2D c = frac::utils::coordOfPointOnLineAt(2.f / 3.f, P0, P1);
                            coords[i][j] = c;
                            firstInternCP = true;
                        }
                    } else {
                        coords[i][j] = (coords[i][j - 1] + coords[i][(j + 1) % nbCtrlPts]) / 2.0f;
                    }
                }
            }
        }
    }

    frac::StructurePrinter printer(structure, true, "output.py", coords);
    printer.exportStruct();
    std::cout << "Structure exported to file output.py" << std::endl;
    return 0;
}
