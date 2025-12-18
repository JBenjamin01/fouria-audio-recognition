#ifndef APP_ESTRATEGIAS_VOTACION_H
#define APP_ESTRATEGIAS_VOTACION_H

#include <cmath>
#include <memory>

// Patrón Strategy para calcular confianza en la votación
class IEstrategiaConfianza {
public:
    virtual ~IEstrategiaConfianza() = default;
    virtual double calcular(int votosMejor, int totalHashesQuery) const = 0;
};

class EstrategiaConfianzaPorcentaje : public IEstrategiaConfianza {
public:
    double calcular(int votosMejor, int totalHashesQuery) const override {
        if (totalHashesQuery == 0) return 0.0;
        double porcentaje = (100.0 * votosMejor) / static_cast<double>(totalHashesQuery);
        if (porcentaje < 0.0) porcentaje = 0.0;
        if (porcentaje > 100.0) porcentaje = 100.0;
        return porcentaje;
    }
};

class EstrategiaConfianzaLogaritmica : public IEstrategiaConfianza {
public:
    double calcular(int votosMejor, int totalHashesQuery) const override {
        if (totalHashesQuery == 0 || votosMejor <= 0) return 0.0;
        double base = static_cast<double>(votosMejor) / static_cast<double>(totalHashesQuery);
        // Penaliza a partir de la segunda coincidencia con una escala logarítmica suave
        double score = std::log1p(votosMejor) * base * 100.0;
        if (score > 100.0) score = 100.0;
        return score;
    }
};

#endif
