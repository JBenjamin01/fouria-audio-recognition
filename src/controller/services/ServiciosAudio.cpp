#include "ServiciosAudio.h"
#include <iostream>

Resultado<DatosAudio> LectorAudioServicio::leer(const std::string& ruta) {
    try {
        auto audio = LectorAudio::leerWAV(ruta);
        return Resultado<DatosAudio>::ok(std::move(audio));
    } catch (const std::exception& ex) {
        return Resultado<DatosAudio>::error(ex.what());
    }
}

LectorAudioMonitoreado::LectorAudioMonitoreado(
    std::unique_ptr<ILectorAudio> base,
    std::shared_ptr<ProgresoObservable> observador
) : base_(std::move(base)), observador_(std::move(observador)) {}

Resultado<DatosAudio> LectorAudioMonitoreado::leer(const std::string& ruta) {
    const auto inicio = std::chrono::high_resolution_clock::now();
    if (observador_) {
        observador_->notificar("lectura_audio", 0.0);
    }

    auto resultado = base_->leer(ruta);

    const auto fin = std::chrono::high_resolution_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fin - inicio).count();

    if (observador_) {
        observador_->notificar("lectura_audio", 1.0);
    }

    if (resultado.esExitoso()) {
        std::cout << "[Perf] Lectura de audio en " << ms << " ms" << std::endl;
    } else {
        std::cerr << "[Perf] Lectura fallida en " << ms << " ms" << std::endl;
    }

    return resultado;
}
