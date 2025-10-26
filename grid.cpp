#include "grid.hpp"
#include <iostream>
#include <cmath>
// #include <omp.h>
#include <fstream>

const int width = 256;
const int height = 256;
const double kinematicViscosity = 5;
const int diffusionIterations = 25;
const int projectionIterations = 20;
const int dx = 1;

void grid::init() {
    currentVelocities.resize(width, vector<Vec>(height, Vec(0, 0)));
    nextVelocities.resize(width, vector<Vec>(height, Vec(0, 0)));
    pressureForces.resize(width, vector<double>(height, 0.0));

    timeStep = 0.02;
    this->alpha = kinematicViscosity * timeStep / (dx * dx);

    // omp_set_num_threads(12);
    // cout << "Using " << omp_get_max_threads() << " threads" << endl;
}

void grid::forces() {
    //     // #pragma omp parallel for
    for (int i = 0; i < width; i++) {
        for (int j = 0; j < height; j++) {
            Vec force;
            if (i < 140 && i >= 116) {
                force = Vec(2, 0);
            }
            else {
                force = Vec(0, 0);
            }

            Vec toAdd(force.x * this->timeStep, force.y * this->timeStep);
            this->currentVelocities[i][j] = this->currentVelocities[i][j].add(toAdd);
        }
    }
    cout << "forces applied" << endl;
}

// Jos Stam's boundary conditions implementation
void grid::setBoundaryConditions(vector<vector<Vec>>& field, int b) {
    // b = 0: no-slip boundaries (velocity = 0)
    // b = 1: x-component boundaries
    // b = 2: y-component boundaries
    
    for (int i = 1; i < width - 1; i++) {
        if (b == 1) {
            // x-component: set vertical boundaries
            field[i][0].x = -field[i][1].x;
            field[i][height-1].x = -field[i][height-2].x;
            // y-component: set to 0
            field[i][0].y = field[i][1].y;
            field[i][height-1].y = field[i][height-2].y;
        } else if (b == 2) {
            // y-component: set vertical boundaries
            field[i][0].y = -field[i][1].y;
            field[i][height-1].y = -field[i][height-2].y;
            // x-component: set to 0
            field[i][0].x = field[i][1].x;
            field[i][height-1].x = field[i][height-2].x;
        } else {
            // scalar field: set vertical boundaries
            field[i][0] = field[i][1];
            field[i][height-1] = field[i][height-2];
        }
    }
    
    for (int j = 1; j < height - 1; j++) {
        if (b == 1) {
            // x-component: set horizontal boundaries
            field[0][j].x = -field[1][j].x;
            field[width-1][j].x = -field[width-2][j].x;
            // y-component: set to 0
            field[0][j].y = field[1][j].y;
            field[width-1][j].y = field[width-2][j].y;
        } else if (b == 2) {
            // y-component: set horizontal boundaries
            field[0][j].y = -field[1][j].y;
            field[width-1][j].y = -field[width-2][j].y;
            // x-component: set to 0
            field[0][j].x = field[1][j].x;
            field[width-1][j].x = field[width-2][j].x;
        } else {
            // scalar field: set horizontal boundaries
            field[0][j] = field[1][j];
            field[width-1][j] = field[width-2][j];
        }
    }
    
    // Corner points
    field[0][0] = Vec(0.5 * (field[1][0].x + field[0][1].x), 
                      0.5 * (field[1][0].y + field[0][1].y));
    field[0][height-1] = Vec(0.5 * (field[1][height-1].x + field[0][height-2].x), 
                             0.5 * (field[1][height-1].y + field[0][height-2].y));
    field[width-1][0] = Vec(0.5 * (field[width-2][0].x + field[width-1][1].x), 
                            0.5 * (field[width-2][0].y + field[width-1][1].y));
    field[width-1][height-1] = Vec(0.5 * (field[width-2][height-1].x + field[width-1][height-2].x), 
                                   0.5 * (field[width-2][height-1].y + field[width-1][height-2].y));
}

void grid::setBoundaryConditions(vector<vector<double>>& field, int b) {
    // For scalar fields (like pressure), use simple boundary conditions
    for (int i = 1; i < width - 1; i++) {
        field[i][0] = field[i][1];
        field[i][height-1] = field[i][height-2];
    }
    
    for (int j = 1; j < height - 1; j++) {
        field[0][j] = field[1][j];
        field[width-1][j] = field[width-2][j];
    }
    
    // Corner points
    field[0][0] = 0.5 * (field[1][0] + field[0][1]);
    field[0][height-1] = 0.5 * (field[1][height-1] + field[0][height-2]);
    field[width-1][0] = 0.5 * (field[width-2][0] + field[width-1][1]);
    field[width-1][height-1] = 0.5 * (field[width-2][height-1] + field[width-1][height-2]);
}

// Legacy boundary functions (kept for compatibility during transition)
Vec grid::getBoundaryVelocity(int i, int j, const vector<vector<Vec>>& velocities) {
    int clamped_i = max(0, min(width - 1, i));
    int clamped_j = max(0, min(height - 1, j));
    return velocities[clamped_i][clamped_j];
}

double grid::getBoundaryPressure(int i, int j, const vector<vector<double>> pressureForces) {
    int clamped_i = max(0, min(width - 1, i));
    int clamped_j = max(0, min(height - 1, j));
    return pressureForces[clamped_i][clamped_j];
}

void grid::diffusion() {
    vector<vector<Vec>> before = currentVelocities;

    for (int iter = 0; iter < diffusionIterations; iter++) {
        // #pragma omp parallel for
        for (int i = 1; i < width - 1; i++) {
            for (int j = 1; j < height - 1; j++) {
                double denominator = 1 + 4 * alpha;
                nextVelocities[i][j].x = (before[i][j].x + alpha * (
                    currentVelocities[i-1][j].x + currentVelocities[i+1][j].x + 
                    currentVelocities[i][j-1].x + currentVelocities[i][j+1].x)) / denominator;
                nextVelocities[i][j].y = (before[i][j].y + alpha * (
                    currentVelocities[i-1][j].y + currentVelocities[i+1][j].y + 
                    currentVelocities[i][j-1].y + currentVelocities[i][j+1].y)) / denominator;
            }
        }
        currentVelocities = nextVelocities;
        setBoundaryConditions(currentVelocities, 0); // Apply boundary conditions
    }
    cout << "diffusion applied" << endl;
}

void grid::advection() {
    // #pragma omp parallel for
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            int x = j;
            int y = height - i - 1;
            double x_new = max(min(x - currentVelocities[i][j].x * timeStep, (double)width - 1), (double)0);
            double y_new = max(min(y - currentVelocities[i][j].y * timeStep, (double)height - 1), (double)0);
            double s = x_new - floor(x_new);
            double t = y_new - floor(y_new);
            int lowX = (int)floor(x_new);
            int lowY = (int)floor(y_new);
            int store = lowY;
            lowY = lowX;
            lowX = height - 1 - store;
            Vec newVelocity;
            newVelocity.x = (1 - s) * (1 - t) * currentVelocities[lowX][lowY].x + s * (1 - t) * currentVelocities[
                min(lowX + 1, width - 1)][lowY].x + (1 - s) * t * currentVelocities[lowX][
                    min(lowY + 1, height - 1)].x + s * t * currentVelocities[min(lowX + 1, width - 1)][min(
                        lowY + 1, height - 1)].x;
                    newVelocity.y = (1 - s) * (1 - t) * currentVelocities[lowX][lowY].y + s * (1 - t) * currentVelocities[
                        min(lowX + 1, width - 1)][lowY].y + (1 - s) * t * currentVelocities[lowX][
                            min(lowY + 1, height - 1)].y + s * t * currentVelocities[min(lowX + 1, width - 1)][min(
                                lowY + 1, height - 1)].y;
                            nextVelocities[i][j] = newVelocity;
        }
    }
    currentVelocities = nextVelocities;
    cout << "advection applied" << endl;
}

void grid::projection() {
    vector<vector<double>> divergence(height, vector<double>(width, 0));

    // #pragma omp parallel for
    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            double u_right = currentVelocities[i][j + 1].x;
            double u_left = currentVelocities[i][j - 1].x;
            double v_up = currentVelocities[i - 1][j].y;
            double v_down = currentVelocities[i + 1][j].y;

            divergence[i][j] = -0.5 * ((u_right - u_left) + (v_up - v_down));
        }
    }

    int iterations = projectionIterations;
    while (iterations--) {
        cout << iterations << endl;

        // #pragma omp parallel for
        for (int i = 1; i < height - 1; i++) {
            for (int j = 1; j < width - 1; j++) {
                if ((i + j) % 2 == 0) {
                    double p_left = pressureForces[i][j - 1];
                    double p_right = pressureForces[i][j + 1];
                    double p_up = pressureForces[i - 1][j];
                    double p_down = pressureForces[i + 1][j];

                    this->pressureForces[i][j] = (divergence[i][j] + p_right + p_left + p_up + p_down) / 4;
                }
            }
        }
        setBoundaryConditions(pressureForces, 0); // Apply boundary conditions

        // #pragma omp parallel for
        for (int i = 1; i < height - 1; i++) {
            for (int j = 1; j < width - 1; j++) {
                if ((i + j) % 2 == 1) {
                    double p_left = pressureForces[i][j - 1];
                    double p_right = pressureForces[i][j + 1];
                    double p_up = pressureForces[i - 1][j];
                    double p_down = pressureForces[i + 1][j];

                    this->pressureForces[i][j] = (divergence[i][j] + p_right + p_left + p_up + p_down) / 4;
                }
            }
        }
        setBoundaryConditions(pressureForces, 0); // Apply boundary conditions
    }

    // #pragma omp parallel for
    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            double p_left = pressureForces[i][j - 1];
            double p_right = pressureForces[i][j + 1];
            double p_up = pressureForces[i - 1][j];
            double p_down = pressureForces[i + 1][j];

            double xGradient = (p_right - p_left) / 2;
            double yGradient = (p_up - p_down) / 2;
            currentVelocities[i][j].x -= xGradient;
            currentVelocities[i][j].y -= yGradient;
        }
    }
    setBoundaryConditions(currentVelocities, 1); // Apply x-component boundaries
    setBoundaryConditions(currentVelocities, 2); // Apply y-component boundaries
    cout << "projection applied" << endl;
}

void grid::renderNext() {
    this->forces();
    this->diffusion();
    this->advection();
    this->projection();
}

void grid::frameGen() {
    for (int i = 0; i < frames.size() - 1; i++) {
        generatedFrames.push_back(frames[i]);
        for (int j = 0; j < 10; j++) {
            vector<vector<Vec>> gen(height, vector<Vec>(width));

    // #pragma omp parallel for
            for (int r = 0; r < height; r++) {
                for (int c = 0; c < width; c++) {
                    gen[r][c].x = (frames[i][r][c].x * (10 - j) + frames[i + 1][r][c].x * (j + 1)) / 11;
                    gen[r][c].y = (frames[i][r][c].y * (10 - j) + frames[i + 1][r][c].y * (j + 1)) / 11;
                }
            }
            generatedFrames.push_back(gen);
        }
    }
    generatedFrames.push_back(frames.back());
}

void grid::writeFramesToFile(const string& filename) {
    ofstream outFile(filename, ios::binary);
    if (!outFile.is_open()) {
        cerr << "Error: Could not open file " << filename << " for writing" << endl;
        return;
    }

    int numFrames = generatedFrames.size();
    outFile.write(reinterpret_cast<const char*>(&numFrames), sizeof(int));
    outFile.write(reinterpret_cast<const char*>(&width), sizeof(int));
    outFile.write(reinterpret_cast<const char*>(&height), sizeof(int));

    for (int f = 0; f < numFrames; f++) {
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                double vx = generatedFrames[f][i][j].x;
                double vy = generatedFrames[f][i][j].y;
                outFile.write(reinterpret_cast<const char*>(&vx), sizeof(double));
                outFile.write(reinterpret_cast<const char*>(&vy), sizeof(double));
            }
        }
        if ((f + 1) % 100 == 0) {
            cout << "Written " << (f + 1) << " frames..." << endl;
        }
    }

    outFile.close();
    cout << "Successfully wrote " << numFrames << " frames to " << filename << endl;
}

void grid::readFramesFromFile(const string& filename) {
    ifstream inFile(filename, ios::binary);
    if (!inFile.is_open()) {
        cerr << "Error: Could not open file " << filename << " for reading" << endl;
        return;
    }

    int numFrames;
    inFile.read(reinterpret_cast<char*>(&numFrames), sizeof(int));

    int fileWidth, fileHeight;
    inFile.read(reinterpret_cast<char*>(&fileWidth), sizeof(int));
    inFile.read(reinterpret_cast<char*>(&fileHeight), sizeof(int));

    if (fileWidth != width || fileHeight != height) {
        cerr << "Error: Grid dimensions mismatch!" << endl;
        cerr << "File has " << fileWidth << "x" << fileHeight << " but current grid is "
            << width << "x" << height << endl;
        inFile.close();
        return;
    }

    generatedFrames.clear();
    generatedFrames.resize(numFrames);

    for (int f = 0; f < numFrames; f++) {
        generatedFrames[f].resize(height);
        for (int i = 0; i < height; i++) {
            generatedFrames[f][i].resize(width);
            for (int j = 0; j < width; j++) {
                double vx, vy;
                inFile.read(reinterpret_cast<char*>(&vx), sizeof(double));
                inFile.read(reinterpret_cast<char*>(&vy), sizeof(double));
                generatedFrames[f][i][j] = Vec(vx, vy);
            }
        }
        if ((f + 1) % 100 == 0) {
            cout << "Read " << (f + 1) << " frames..." << endl;
        }
    }

    inFile.close();
    cout << "Successfully read " << numFrames << " frames from " << filename << endl;
}
