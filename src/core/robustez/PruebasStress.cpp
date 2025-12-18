// src/robustez/PruebasStress.cpp
#include "PruebasStress.h"
#include "../../model/procesamiento/Espectrograma.h"
#include "../../model/procesamiento/DetectorPicos.h"
#include "../../model/procesamiento/GeneradorHashes.h"
#include "../../model/busqueda/BuscadorCanciones.h"
#include <iostream>
#include <random>
#include <chrono>
#include <iomanip>
#include <cmath>

DatosAudio PruebasStress::agregarRuido(const DatosAudio& audioOriginal, float nivelRuido) {
    DatosAudio audioRuidoso = audioOriginal;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-1.0, 1.0);

    for (size_t i = 0; i < audioRuidoso.muestras.size(); i++) {
        float ruido = static_cast<float>(dis(gen)) * nivelRuido;
        audioRuidoso.muestras[i] += ruido;
        if (audioRuidoso.muestras[i] > 1.0f) audioRuidoso.muestras[i] = 1.0f;
        if (audioRuidoso.muestras[i] < -1.0f) audioRuidoso.muestras[i] = -1.0f;
    }
    return audioRuidoso;
}

// NUEVO: Algoritmo de Resampling para cambiar velocidad/tono
DatosAudio PruebasStress::cambiarVelocidad(const DatosAudio& audioOriginal, float factor) {
    DatosAudio audioMod = audioOriginal;
    size_t nuevasMuestras = (size_t)(audioOriginal.muestras.size() / factor);
    audioMod.muestras.resize(nuevasMuestras);
    
    // Interpolación Lineal
    for (size_t i = 0; i < nuevasMuestras; i++) {
        double indiceOriginal = i * factor;
        size_t idx1 = (size_t)indiceOriginal;
        size_t idx2 = idx1 + 1;
        
        if (idx2 >= audioOriginal.muestras.size()) idx2 = idx1;
        
        double frac = indiceOriginal - idx1;
        
        // Valor interpolado
        float valor = audioOriginal.muestras[idx1] * (1.0 - frac) + 
                      audioOriginal.muestras[idx2] * frac;
        
        audioMod.muestras[i] = valor;
    }
    
    // Ajustar duración
    audioMod.duracion = audioOriginal.duracion / factor;
    return audioMod;
}

PruebasStress::ReporteBenchmark PruebasStress::ejecutarBenchmark(const std::string& rutaArchivo) {
    ReporteBenchmark reporte = {0,0,0,0,0};
    using namespace std::chrono;

    std::cout << "\n--- Iniciando Benchmark ---" << std::endl;
    
    auto t1 = high_resolution_clock::now();
    DatosAudio audio = LectorAudio::leerWAV(rutaArchivo);
    auto t2 = high_resolution_clock::now();
    reporte.tiempoLectura = duration<double, std::milli>(t2 - t1).count();

    t1 = high_resolution_clock::now();
    Espectrograma::Configuracion configEsp;
    configEsp.tamanoVentana = 1024;
    configEsp.solapamiento = 512;
    configEsp.aplicarHamming = true;
    auto espectrograma = Espectrograma::calcular(audio, configEsp);
    t2 = high_resolution_clock::now();
    reporte.tiempoEspectrograma = duration<double, std::milli>(t2 - t1).count();

    t1 = high_resolution_clock::now();
    DetectorPicos::Configuracion configPicos;
    configPicos.umbralMagnitud = 0.1;
    configPicos.usarAdaptativo = true;
    auto resPicos = DetectorPicos::detectarPicos(espectrograma, configPicos);
    auto picosFiltrados = DetectorPicos::filtrarPicos(resPicos.picos, 0.15, 30.0, 5000.0);
    t2 = high_resolution_clock::now();
    reporte.tiempoPicos = duration<double, std::milli>(t2 - t1).count();

    t1 = high_resolution_clock::now();
    GeneradorHashes::Configuracion configHash;
    configHash.ventanaTemporalMs = 2000.0;
    auto resHashes = GeneradorHashes::generarHashes(picosFiltrados, configHash);
    t2 = high_resolution_clock::now();
    reporte.tiempoHashes = duration<double, std::milli>(t2 - t1).count();

    reporte.tiempoTotal = reporte.tiempoLectura + reporte.tiempoEspectrograma + 
                          reporte.tiempoPicos + reporte.tiempoHashes;
    return reporte;
}

void PruebasStress::mostrarReporteBenchmark(const ReporteBenchmark& r) {
    std::cout << "\n=== RESULTADOS DEL BENCHMARK (Velocidad) ===" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "1. Lectura WAV:       " << std::setw(8) << r.tiempoLectura << " ms" << std::endl;
    std::cout << "2. FFT/Espectrograma: " << std::setw(8) << r.tiempoEspectrograma << " ms" << std::endl;
    std::cout << "3. Detección Picos:   " << std::setw(8) << r.tiempoPicos << " ms" << std::endl;
    std::cout << "4. Generación Hashes: " << std::setw(8) << r.tiempoHashes << " ms" << std::endl;
    std::cout << "--------------------------------" << std::endl;
    std::cout << "TIEMPO TOTAL:         " << std::setw(8) << r.tiempoTotal << " ms" << std::endl;
}

void PruebasStress::testRobustez(const std::string& rutaArchivo, BaseDatosHashes& db) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "       PRUEBA DE ROBUSTEZ Y PRECISIÓN   " << std::endl;
    std::cout << "========================================" << std::endl;

    DatosAudio audioLimpio = LectorAudio::leerWAV(rutaArchivo);
    
    // Configuración
    Espectrograma::Configuracion configEsp;
    configEsp.tamanoVentana = 1024;
    configEsp.solapamiento = 512;
    configEsp.aplicarHamming = true;

    DetectorPicos::Configuracion configPicos;
    configPicos.usarAdaptativo = true; 
    configPicos.umbralMagnitud = 0.15; 

    GeneradorHashes::Configuracion configHash;
    configHash.ventanaTemporalMs = 2000.0;

    BuscadorCanciones::Configuracion configBuscador;
    configBuscador.mostrarProgreso = false;
    BuscadorCanciones buscador(db, configBuscador);

    // Variables para métricas
    int pruebasTotales = 0;
    int pruebasExitosas = 0;

    // --- TEST 1: RUIDO ---
    std::cout << "\n--- TEST 1: Tolerancia al Ruido ---" << std::endl;
    std::vector<float> nivelesRuido = {0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f};
    
    for (float nivel : nivelesRuido) {
        pruebasTotales++;
        DatosAudio audioQuery = agregarRuido(audioLimpio, nivel);
        
        auto espectrograma = Espectrograma::calcular(audioQuery, configEsp);
        auto picos = DetectorPicos::detectarPicos(espectrograma, configPicos);
        auto picosFilt = DetectorPicos::filtrarPicos(picos.picos, 0.15, 30.0, 5000.0);
        auto hashes = GeneradorHashes::generarHashes(picosFilt, configHash);

        auto resultados = buscador.buscarTopN(hashes.hashes, 1);
        
        std::cout << "Ruido " << std::setw(3) << (int)(nivel*100) << "%: ";
        if (!resultados.empty() && resultados[0].encontrado) {
            std::cout << "[EXITO] Confianza: " << std::fixed << std::setprecision(1) 
                      << resultados[0].confianza << "%" << std::endl;
            pruebasExitosas++;
        } else {
            std::cout << "[FALLO] No identificado" << std::endl;
        }
    }

    // --- TEST 2: VELOCIDAD/TONO ---
    std::cout << "\n--- TEST 2: Variación de Velocidad (Time Stretch) ---" << std::endl;
    std::vector<float> factores = {1.0f, 1.01f, 1.02f, 1.05f, 0.99f, 0.98f, 0.95f};

    for (float factor : factores) {
        pruebasTotales++;
        DatosAudio audioSpeed = cambiarVelocidad(audioLimpio, factor);
        
        auto espectrograma = Espectrograma::calcular(audioSpeed, configEsp);
        auto picos = DetectorPicos::detectarPicos(espectrograma, configPicos);
        auto picosFilt = DetectorPicos::filtrarPicos(picos.picos, 0.15, 30.0, 5000.0);
        auto hashes = GeneradorHashes::generarHashes(picosFilt, configHash);

        auto resultados = buscador.buscarTopN(hashes.hashes, 1);
        
        std::cout << "Velocidad x" << std::fixed << std::setprecision(2) << factor << ": ";
        if (!resultados.empty() && resultados[0].encontrado) {
            std::cout << "[EXITO] Confianza: " << std::fixed << std::setprecision(1) 
                      << resultados[0].confianza << "%" << std::endl;
            pruebasExitosas++;
        } else {
            std::cout << "[FALLO] No identificado" << std::endl;
        }
    }

    // --- REPORTE FINAL DE MÉTRICAS ---
    std::cout << "\n========================================" << std::endl;
    std::cout << "         RESULTADOS DE PRECISION        " << std::endl;
    std::cout << "========================================" << std::endl;
    
    double accuracy = (double)pruebasExitosas / pruebasTotales * 100.0;
    
    std::cout << "Total Pruebas: " << pruebasTotales << std::endl;
    std::cout << "Exitosas:      " << pruebasExitosas << std::endl;
    std::cout << "Fallidas:      " << (pruebasTotales - pruebasExitosas) << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "ACCURACY (Precision Global): " << std::fixed << std::setprecision(2) << accuracy << "%" << std::endl;
    
    if (accuracy > 80.0) std::cout << "Calificación: EXCELENTE ROBUSTEZ" << std::endl;
    else if (accuracy > 50.0) std::cout << "Calificación: ROBUSTEZ MEDIA" << std::endl;
    else std::cout << "Calificación: BAJA ROBUSTEZ" << std::endl;
}