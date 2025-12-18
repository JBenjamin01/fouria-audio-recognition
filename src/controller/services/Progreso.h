#ifndef APP_PROGRESO_H
#define APP_PROGRESO_H

#include <functional>
#include <string>
#include <vector>

// Implementa patrón Observer para notificar avance sin acoplar a consola
class ProgresoObservable {
public:
    using Callback = std::function<void(const std::string&, double)>;

    void suscribir(Callback cb) { observadores_.push_back(std::move(cb)); }

    void notificar(const std::string& etapa, double progreso01) {
        for (const auto& cb : observadores_) {
            cb(etapa, progreso01);
        }
    }

private:
    std::vector<Callback> observadores_;
};

#endif
