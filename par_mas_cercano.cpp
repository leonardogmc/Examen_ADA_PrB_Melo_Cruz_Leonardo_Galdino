#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
struct Punto {
    double x;
    double y;
};
struct Resultado {
    Punto a;
    Punto b;
    double distSq;
    double distancia() const {
        return std::sqrt(distSq);
    }
};
inline double distCuadrada(const Punto& p1, const Punto& p2) {
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    return dx * dx + dy * dy;
}
inline bool compararPorX(const Punto& a, const Punto& b) {
    return (a.x != b.x) ? (a.x < b.x) : (a.y < b.y);
}
inline bool compararPorY(const Punto& a, const Punto& b) {
    return (a.y != b.y) ? (a.y < b.y) : (a.x < b.x);
}
inline bool mismoPar(const Resultado& r1, const Resultado& r2) {
    auto iguales = [](const Punto& p, const Punto& q) {
        return p.x == q.x && p.y == q.y;
    };
    return (iguales(r1.a, r2.a) && iguales(r1.b, r2.b)) ||
           (iguales(r1.a, r2.b) && iguales(r1.b, r2.a));
}
// Fuerza bruta O(n^2) para validación
Resultado parMasCercanoFuerzaBruta(const std::vector<Punto>& pts) {
    if (pts.size() < 2) {
        throw std::invalid_argument("Se requieren al menos 2 puntos.");
    }
    Resultado mejor{pts[0], pts[1], std::numeric_limits<double>::infinity()};
    const size_t n = pts.size();
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            double dSq = distCuadrada(pts[i], pts[j]);
            if (dSq < mejor.distSq) {
                mejor = {pts[i], pts[j], dSq};
            }
        }
    }
    return mejor;
}
// Núcleo recursivo Divide y Vencerás: O(n log n)
// Postcondición: pts[izq..der) queda ordenado ascendentemente por coordenada Y.
// ops acumula: comparaciones dentro de std::merge + cálculos de distancia.
Resultado dividirYConquistar(std::vector<Punto>& pts,
                             std::vector<Punto>& aux,
                             std::vector<Punto>& franja,
                             int izq,
                             int der,
                             long long& ops) {
    int n = der - izq;
    // Caso base (n <= 3): fuerza bruta O(1) + inserción directa por Y en O(1)
    if (n <= 3) {
        Resultado mejor{pts[izq], pts[izq + 1], std::numeric_limits<double>::infinity()};
        for (int i = izq; i < der; ++i) {
            for (int j = i + 1; j < der; ++j) {
                ++ops; // Cálculo de distancia en caso base
                double dSq = distCuadrada(pts[i], pts[j]);
                if (dSq < mejor.distSq) {
                    mejor = {pts[i], pts[j], dSq};
                }
            }
        }
        for (int i = izq + 1; i < der; ++i) {
            Punto clave = pts[i];
            int j = i - 1;
            while (j >= izq && compararPorY(clave, pts[j])) {
                pts[j + 1] = pts[j];
                --j;
            }
            pts[j + 1] = clave;
        }
        return mejor;
    }
    int mid = izq + n / 2;
    double midX = pts[mid].x;
    Resultado resIzq = dividirYConquistar(pts, aux, franja, izq, mid, ops);
    Resultado resDer = dividirYConquistar(pts, aux, franja, mid, der, ops);
    Resultado mejor = (resIzq.distSq <= resDer.distSq) ? resIzq : resDer;
    // Mezcla por Y en O(n), contando cada comparación del merge
    std::merge(pts.begin() + izq, pts.begin() + mid,
               pts.begin() + mid, pts.begin() + der,
               aux.begin() + izq,
               [&ops](const Punto& a, const Punto& b) {
                   ++ops;
                   return compararPorY(a, b);
               });
    std::copy(aux.begin() + izq, aux.begin() + der, pts.begin() + izq);
    // Construir la franja central en O(n) ya ordenada por Y
    franja.clear();
    for (int i = izq; i < der; ++i) {
        double dx = pts[i].x - midX;
        if (dx * dx < mejor.distSq) {
            franja.push_back(pts[i]);
        }
    }
    // Revisar vecinos en la franja (máximo 7 por punto)
    const size_t m = franja.size();
    for (size_t i = 0; i < m; ++i) {
        for (size_t j = i + 1; j < m; ++j) {
            double dy = franja[j].y - franja[i].y;
            if (dy * dy >= mejor.distSq) {
                break;
            }
            ++ops; // Cálculo de distancia en la franja
            double dSq = distCuadrada(franja[i], franja[j]);
            if (dSq < mejor.distSq) {
                mejor = {franja[i], franja[j], dSq};
            }
        }
    }
    return mejor;
}
// Modifica pts in-place para evitar copias O(n) extra durante el benchmark
Resultado parMasCercanoDyC(std::vector<Punto>& pts, long long& ops) {
    if (pts.size() < 2) {
        throw std::invalid_argument("Se requieren al menos 2 puntos.");
    }
    ops = 0;
    std::sort(pts.begin(), pts.end(), compararPorX);
    std::vector<Punto> aux(pts.size());
    std::vector<Punto> franja;
    franja.reserve(pts.size());
    return dividirYConquistar(pts, aux, franja, 0, static_cast<int>(pts.size()), ops);
}
void imprimirResultado(const std::string& etiqueta, const Resultado& r) {
    std::cout << etiqueta << "\n"
              << "  Par mas cercano : (" << r.a.x << ", " << r.a.y << ") y ("
              << r.b.x << ", " << r.b.y << ")\n"
              << "  Distancia^2     : " << r.distSq << "\n"
              << "  Distancia exacta: " << r.distancia() << "\n";
}
void validarCasosClave() {
    std::vector<Punto> dataset = {
        {8.10, -4.95}, {7.90, -5.00}, {8.25, -4.90}, {8.00, -5.12}, {8.20, -5.08},
        {-9.00, -4.00}, {-15.00, -4.00}, {-6.00, -4.00}, {-12.00, -4.00},
        {-0.04, 5.00}, {0.04, 5.06},
        {4.00, 1.50}, {4.00, -3.00}, {4.00, 0.00}, {4.00, -1.50},
        {-2.95, 1.95}, {-3.20, 2.00}, {-2.70, 2.00}, {-3.05, 2.10}, {-2.85, 2.15}
    };
    std::vector<Punto> copiaDyC = dataset;
    long long opsValidacion = 0;
    Resultado resDyC = parMasCercanoDyC(copiaDyC, opsValidacion);
    Resultado resFB = parMasCercanoFuerzaBruta(dataset);
    std::cout << std::fixed << std::setprecision(10);
    imprimirResultado("[Divide y Venceras O(n log n)]", resDyC);
    std::cout << "\n";
    imprimirResultado("[Fuerza Bruta O(n^2)]", resFB);
    std::cout << "\n";
    constexpr double EPS = 1e-12;
    if (std::abs(resDyC.distancia() - resFB.distancia()) < EPS && mismoPar(resDyC, resFB)) {
        std::cout << "VALIDACION EXITOSA (ops = " << opsValidacion << ").\n\n";
    } else {
        std::cout << "ERROR DE VALIDACION.\n\n";
    }
}
void ejecutarExperimento() {
    const std::vector<int> tamanios = {10000, 20000, 40000, 80000, 160000, 320000, 640000};
    constexpr int CORRIDAS = 5;
    std::mt19937_64 rng(42);
    std::uniform_real_distribution<double> distCoord(-1e6, 1e6);
    // Acumulador volatile para impedir que -O2 descarte llamadas
    volatile double checksum = 0.0;
    std::cout << "=== Experimento de complejidad O(n log n) (" << CORRIDAS
              << " corridas por n) ===\n";
    std::cout << "Operaciones = comparaciones en std::merge + calculos de distancia\n\n";
    std::cout << std::right
              << std::setw(10) << "n"
              << std::setw(15) << "Tiempo (ms)"
              << std::setw(16) << "Operaciones"
              << std::setw(20) << "Tiempo/(n log2 n)"
              << std::setw(18) << "Ops/(n log2 n)" << "\n";
    std::cout << std::string(79, '-') << "\n";
    for (int n : tamanios) {
        double sumaTiempoMs = 0.0;
        long long sumaOps = 0;
        for (int c = 0; c < CORRIDAS; ++c) {
            std::vector<Punto> pts(n);
            for (int i = 0; i < n; ++i) {
                pts[i] = {distCoord(rng), distCoord(rng)};
            }
            long long ops = 0;
            auto inicio = std::chrono::steady_clock::now();
            Resultado res = parMasCercanoDyC(pts, ops);
            auto fin = std::chrono::steady_clock::now();
            sumaTiempoMs += std::chrono::duration<double, std::milli>(fin - inicio).count();
            sumaOps += ops;
            checksum = checksum + res.distSq;
        }
        double tiempoProm = sumaTiempoMs / CORRIDAS;
        double opsProm = static_cast<double>(sumaOps) / CORRIDAS;
        double nLogN = static_cast<double>(n) * std::log2(static_cast<double>(n));
        double razonTiempo = tiempoProm / nLogN;
        double razonOps = opsProm / nLogN;
        std::cout << std::right
                  << std::setw(10) << n
                  << std::setw(15) << std::fixed << std::setprecision(3) << tiempoProm
                  << std::setw(16) << std::fixed << std::setprecision(0) << opsProm
                  << std::setw(20) << std::scientific << std::setprecision(4) << razonTiempo
                  << std::setw(18) << std::fixed << std::setprecision(4) << razonOps
                  << "\n";
    }
}
int main() {
    validarCasosClave();
    ejecutarExperimento();
    return 0;
}