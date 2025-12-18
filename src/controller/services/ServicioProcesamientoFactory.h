#ifndef APP_SERVICIO_PROCESAMIENTO_FACTORY_H
#define APP_SERVICIO_PROCESAMIENTO_FACTORY_H

#include <memory>
#include "ServiciosAudio.h"
#include "Progreso.h"
#include "EstrategiasVotacion.h"

// Patrón Factory Method para componer servicios y decoradores en un solo lugar
class ServicioProcesamientoFactory {
public:
    static std::unique_ptr<ILectorAudio> crearLectorAudio(
        std::shared_ptr<ProgresoObservable> observador
    ) {
        auto base = std::make_unique<LectorAudioServicio>();
        return std::make_unique<LectorAudioMonitoreado>(std::move(base), std::move(observador));
    }

    static std::shared_ptr<IEstrategiaConfianza> crearEstrategiaConfianzaPorcentaje() {
        return std::make_shared<EstrategiaConfianzaPorcentaje>();
    }

    static std::shared_ptr<IEstrategiaConfianza> crearEstrategiaConfianzaLogaritmica() {
        return std::make_shared<EstrategiaConfianzaLogaritmica>();
    }
};

#endif
