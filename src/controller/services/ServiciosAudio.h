#ifndef APP_SERVICIOS_AUDIO_H
#define APP_SERVICIOS_AUDIO_H

#include <memory>
#include <string>
#include <chrono>
#include "../../model/audio/LectorAudio.h"
#include "Resultado.h"
#include "Progreso.h"

// Patrón Decorator + polimorfismo para el servicio de lectura de audio
class ILectorAudio {
public:
    virtual ~ILectorAudio() = default;
    virtual Resultado<DatosAudio> leer(const std::string& ruta) = 0;
};

// Implementación concreta que adapta las funciones estáticas existentes
class LectorAudioServicio : public ILectorAudio {
public:
    Resultado<DatosAudio> leer(const std::string& ruta) override;
};

// Decorador que añade monitoreo/tiempos y notificaciones de progreso
class LectorAudioMonitoreado : public ILectorAudio {
public:
    LectorAudioMonitoreado(std::unique_ptr<ILectorAudio> base,
                           std::shared_ptr<ProgresoObservable> observador);
    Resultado<DatosAudio> leer(const std::string& ruta) override;

private:
    std::unique_ptr<ILectorAudio> base_;
    std::shared_ptr<ProgresoObservable> observador_;
};

#endif
