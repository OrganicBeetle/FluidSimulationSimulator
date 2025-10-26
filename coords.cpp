#include "coords.hpp"
#include <cmath>

Vec Vec::add(const Vec& other) const {
    return Vec(x + other.x, y + other.y);
}

Vec Vec::sub(const Vec& other) const {
    return Vec(x - other.x, y - other.y);
}

double Vec::dot(const Vec& other) const {
    return x * other.x + y * other.y;
}

double Vec::magnitude() const {
    return sqrt(x * x + y * y);
}

