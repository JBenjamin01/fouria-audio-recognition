// src/robustez/PruebasStress.h
#ifndef PRUEBAS_STRESS_H
#define PRUEBAS_STRESS_H

#include "../../model/audio/LectorAudio.h"
#include "../../model/indexacion/BaseDatosHashes.h"
#include <string>
#include <vector>

class PruebasStress {
public:
    struct ReporteBenchmark {
        double tiempoLectura;
        double tiempoEspectrograma;
        double tiempoPicos;
        double tiempoHashes;
        double tiempoTotal;
    };

    // 1. Ruido Blanco
    static DatosAudio agregarRuido(const DatosAudio& audioOriginal, float nivelRuido);

    // 2. Cambio de Velocidad/Tono (Time Stretch + Pitch Shift)
    // factor: 1.0 = normal, 1.1 = 10% más rápido (agudo), 0.9 = 10% más lento (grave)
    static DatosAudio cambiarVelocidad(const DatosAudio& audioOriginal, float factor);

    // 3. Benchmark
    static ReporteBenchmark ejecutarBenchmark(const std::string& rutaArchivo);

    // 4. Test Completo de Robustez (Ruido + Velocidad)
    static void testRobustez(const std::string& rutaArchivo, BaseDatosHashes& db);

    static void mostrarReporteBenchmark(const ReporteBenchmark& reporte);
};

#endif