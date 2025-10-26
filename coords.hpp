class Vec {
public:
    double x;
    double y;
    
    // Default constructor
    Vec() : x(0.0), y(0.0) {}
    
    // Parameterized constructor
    Vec(double x, double y) : x(x), y(y) {}
    
    // Instance methods
    Vec add(const Vec& other) const;
    Vec sub(const Vec& other) const;
    double dot(const Vec& other) const;
    double magnitude() const;
};
