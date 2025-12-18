#ifndef APP_RESULTADO_H
#define APP_RESULTADO_H

#include <string>
#include <utility>

// Resultado<T>: contenedor ligero para operaciones que pueden fallar
// Demuestra templates y manejo explícito de errores sin excepciones en el flujo normal
// (las excepciones se convierten a mensajes de error).
template <typename T>
class Resultado {
public:
    static Resultado ok(T valor) {
        return Resultado(std::move(valor), std::string());
    }

    static Resultado error(std::string mensaje) {
        return Resultado(T{}, std::move(mensaje));
    }

    bool esExitoso() const { return mensajeError_.empty(); }
    const T& valor() const { return valor_; }
    T& valor() { return valor_; }
    const std::string& mensajeError() const { return mensajeError_; }

private:
    Resultado(T valor, std::string error)
        : valor_(std::move(valor)), mensajeError_(std::move(error)) {}

    T valor_;
    std::string mensajeError_;
};

#endif
