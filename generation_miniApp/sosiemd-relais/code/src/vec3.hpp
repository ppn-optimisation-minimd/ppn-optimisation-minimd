// Vecteur de trois réels.
//
// Il est complété à quatre doubles (32 octets, alignés sur 32) pour qu'une
// position ou une force se lise ou s'écrive en un seul accès AVX (voir
// force.cpp). La quatrième composante vaut toujours 0. Les opérations
// élément par élément la traitent comme les autres (0 + 0, 0 − 0, s × 0 restent
// nuls) : le compilateur peut ainsi faire une seule opération vectorielle par
// vecteur. Le produit scalaire, lui, ne porte que sur x, y, z.
#pragma once

struct alignas(32) Vec3 {
    double x = 0, y = 0, z = 0;
    double unused = 0;

    Vec3& operator+=(const Vec3& b) { x += b.x; y += b.y; z += b.z; unused += b.unused; return *this; }
    Vec3& operator-=(const Vec3& b) { x -= b.x; y -= b.y; z -= b.z; unused -= b.unused; return *this; }
};

inline Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z, a.unused - b.unused}; }
inline Vec3 operator*(double s, const Vec3& a) { return {s * a.x, s * a.y, s * a.z, s * a.unused}; }
inline double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
