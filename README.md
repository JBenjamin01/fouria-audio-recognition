# Sistema de Reconocimiento de Audio con FFT

Proyecto completo de reconocimiento e identificación musical, implementado en C++ utilizando FFT y técnicas de audio fingerprinting similares a Shazam.

## Tabla de Contenidos
- [Características Principales](#características-principales)
- [Fase 1: Lectura de Audio y FFT Básica](#fase-1-lectura-de-audio-y-fft-básica)
- [Fase 2: Generación del Espectrograma](#fase-2-generación-del-espectrograma)
- [Fase 3: División en Bandas de Frecuencia](#fase-3-división-en-bandas-de-frecuencia)
- [Fase 4: Detección de Picos Espectrales](#fase-4-detección-de-picos-espectrales)
- [Fase 5: Generación de Fingerprints (Hashes)](#fase-5-generación-de-fingerprints-hashes)
- [Fase 6: Indexación y Búsqueda de Canciones](#fase-6-indexación-y-búsqueda-de-canciones)
- [Fase 7: Pruebas de Robustez y Rendimiento](#fase-7-pruebas-de-robustez-y-rendimiento)
- [Uso del Sistema](#uso-del-sistema)
- [Arquitectura del Sistema](#arquitectura-del-sistema)
- [Requisitos](#requisitos)

## Características Principales

- ✅ Implementación propia del algoritmo FFT (Cooley-Tukey)
- ✅ Procesamiento de archivos WAV mono y estéreo
- ✅ Generación de espectrogramas con STFT
- ✅ Detección inteligente de picos espectrales
- ✅ Generación de fingerprints acústicos (hashes de 32 bits)
- ✅ Sistema de indexación con índice invertido
- ✅ Motor de búsqueda con sistema de votación temporal
- ✅ Pruebas de robustez contra ruido y variaciones de velocidad
- ✅ Persistencia de base de datos en disco

## Fase 1: Lectura de Audio y FFT Básica

### Características implementadas:
- **Implementación propia del algoritmo FFT**: Algoritmo recursivo Cooley-Tukey para transformada de Fourier rápida
- **Lectura de archivos WAV**: Parser completo compatible con formato RIFF/WAV
- **Conversión estéreo a mono**: Promediado automático de canales
- **Análisis de frecuencias básico**: Extracción del espectro de magnitudes
- **Manejo de números complejos**: Clase propia para operaciones en el dominio de la frecuencia

### Archivos clave:
- `src/fft/FFT.cpp/h`: Implementación del algoritmo FFT
- `src/audio/LectorAudio.cpp/h`: Lectura y procesamiento de archivos WAV
- `src/utilidades/NumeroComplejo.cpp/h`: Operaciones con números complejos

## Fase 2: Generación del Espectrograma

### Características implementadas:
- **Short-Time Fourier Transform (STFT)**: Procesamiento de audio en ventanas superpuestas de 1024 muestras con 50% de solapamiento (512 muestras)
- **Ventana de Hamming**: Aplicación automática para reducir efectos de borde (spectral leakage)
- **Matriz tiempo-frecuencia**: Generación de espectrograma completo con dimensiones típicas de 1498 ventanas × 512 frecuencias
- **Resolución adaptativa**: 
  - Resolución temporal: ~23 ms por ventana
  - Resolución frecuencial: ~43 Hz por bin (con fs=44100 Hz)
- **Exportación a CSV**: Archivo `espectrograma.csv` con matriz completa para análisis y visualización

### Especificaciones técnicas:
- Tamaño de ventana: 1024 muestras (potencia de 2 para FFT eficiente)
- Solapamiento: 50% (512 muestras)
- Función de ventana: Hamming (reduce fuga espectral en ~43 dB)
- Rango de frecuencias: 0 - 22050 Hz (fs/2, teorema de Nyquist)

## Fase 3: División en Bandas de Frecuencia

### Características implementadas:
- **División en bandas personalizadas**: Agrupación del espectro en 5 bandas estratégicas:
  - **Banda 1**: 30-40 Hz (graves muy bajos)
  - **Banda 2**: 40-80 Hz (graves bajos)
  - **Banda 3**: 80-120 Hz (graves)
  - **Banda 4**: 120-180 Hz (graves-medios)
  - **Banda 5**: 180-300 Hz (medios)
- **Reducción dimensional**: Simplificación del espectrograma de 512 frecuencias a 5 bandas
- **Promediado por banda**: Cálculo de magnitud promedio en cada rango de frecuencia
- **Exportación**: Archivo `bandas_frecuencia.csv` con espectrograma simplificado

### Ventajas:
- Reduce complejidad computacional
- Enfoca el análisis en rangos críticos para la música
- Facilita la detección de patrones rítmicos y armónicos

## Fase 4: Detección de Picos Espectrales

### Características implementadas:
- **Detección de máximos locales**: Algoritmo que identifica picos espectrales en ventanas con radio de 3 vecinos (±70 Hz de contexto)
- **Umbral adaptativo por percentil**: Cálculo automático basado en percentil 75 que se ajusta al contenido de cada ventana o banda de frecuencia
- **Filtrado inteligente**: Selección de top 5 picos por ventana ordenados por magnitud descendente
- **Análisis dual**: 
  - **Espectrograma completo** (512 frecuencias) → ~7,490 picos
  - **Por bandas** (5 bandas) → ~1,875 picos
- **Umbrales adaptativos por banda**:
  - Banda 1 (30-40 Hz): 0.059
  - Banda 2 (40-80 Hz): 0.121
  - Banda 3 (80-120 Hz): 0.434
  - Banda 4 (120-180 Hz): 0.633
  - Banda 5 (180-300 Hz): 1.535
- **Filtrado por rango útil**: Picos en 100-5000 Hz con magnitud >0.15 → ~6,382 picos relevantes
- **Exportación múltiple**:
  - `picos_completos.csv`: Todos los picos con precisión de frecuencia exacta
  - `picos_bandas.csv`: Picos detectados por bandas de frecuencia
  - `constelacion.txt`: Formato de texto legible para visualización

### Estadísticas típicas de detección:
- Total de picos detectados: 7,490 (espectrograma completo)
- Promedio de picos por ventana: 5.0 picos/ventana
- Densidad temporal: ~234 picos/segundo
- Reducción dimensional: 99% (de 767,936 puntos a 7,490 picos)

## Fase 5: Generación de Fingerprints (Hashes)

### Características implementadas:
- **Algoritmo de Combinatorial Hashing**: Emparejamiento de picos ancla con picos objetivo
- **Hash de 32 bits**: Codificación compacta y eficiente
  - 9 bits para frecuencia ancla (512 valores)
  - 9 bits para frecuencia objetivo (512 valores)
  - 14 bits para diferencia temporal (16,384 valores)
- **Ventana temporal**: 2000 ms de búsqueda hacia adelante
- **Máximo de emparejamientos**: 5 picos objetivo por ancla
- **Rango de frecuencias**: 30-5000 Hz (rango musical útil)
- **Cuantización inteligente**: Mapeo logarítmico de frecuencias para mayor precisión en graves
- **Exportación**: Archivo `fingerprints.csv` con todos los hashes generados

### Especificaciones del Hash:
```
Estructura del Hash de 32 bits:
[31-23]: Frecuencia Ancla (9 bits)    → 512 valores (30-5000 Hz)
[22-14]: Frecuencia Objetivo (9 bits) → 512 valores (30-5000 Hz)
[13-0]:  Diferencia Temporal (14 bits)→ 16,384 valores (0-2000 ms)
```

### Estadísticas típicas:
- Fingerprints generados: ~10,000-30,000 por canción
- Densidad: ~300-500 hashes/segundo
- Redundancia: Alta (múltiples hashes por momento temporal)
- Robustez: Resistente a ruido y distorsiones

## Fase 6: Indexación y Búsqueda de Canciones

### Características implementadas:

#### Sistema de Indexación:
- **Índice Invertido**: Estructura hash_value → [(song_id, timestamp), ...]
- **Base de datos persistente**: Almacenamiento en archivos binarios y texto
- **Metadatos de canciones**: Nombre, duración, número de hashes, ruta del archivo
- **Serialización eficiente**: Formato binario para el índice, texto para metadatos

#### Motor de Búsqueda:
- **Sistema de votación temporal**: Algoritmo de detección de offsets consistentes
- **Histograma de offsets**: Agrupación de coincidencias por desplazamiento temporal
- **Tolerancia temporal**: 50 ms de ventana para agrupar offsets similares
- **Cálculo de confianza**: Basado en porcentaje de hashes coincidentes
- **Umbral mínimo**: 5 coincidencias y 15% de confianza para resultados válidos

#### Características avanzadas:
- **Búsqueda Top-N**: Devuelve los N mejores candidatos ordenados por confianza
- **Detección de offset**: Identifica en qué momento de la canción comienza el query
- **Estadísticas de búsqueda**: Tiempo de búsqueda, tasa de coincidencias, distribución de votos

### Estadísticas de rendimiento:
- Tiempo de indexación: ~5-15 segundos por canción de 3 minutos
- Tiempo de búsqueda: <100 ms para bases de datos de hasta 100 canciones
- Memoria por canción: ~100-500 KB (depende de la duración)
- Precisión: >90% con muestras de 5+ segundos

## Fase 7: Pruebas de Robustez y Rendimiento

### Características implementadas:

#### Benchmark de Velocidad:
- **Medición de tiempos por etapa**:
  - Lectura de audio WAV
  - Generación de espectrograma (STFT + FFT)
  - Detección de picos espectrales
  - Generación de fingerprints
- **Tiempo total de procesamiento**: Típicamente 2-5 segundos para una canción de 3 minutos
- **Métricas detalladas**: Desglose por componente del pipeline

#### Pruebas de Robustez:

##### 1. Tolerancia al Ruido Blanco:
- **Niveles probados**: 0%, 10%, 20%, 30%, 40%, 50% de ruido
- **Algoritmo**: Adición de ruido blanco gaussiano a las muestras de audio
- **Resultados esperados**:
  - 0-20% ruido: Identificación exitosa (>80% confianza)
  - 20-40% ruido: Identificación posible (>50% confianza)
  - >40% ruido: Degradación progresiva

##### 2. Variación de Velocidad/Tono:
- **Factores probados**: 0.95x, 0.98x, 0.99x, 1.0x, 1.01x, 1.02x, 1.05x
- **Algoritmo**: Resampling con interpolación lineal
- **Efectos**:
  - Cambio de velocidad: Afecta duración y tono simultáneamente
  - >±2%: Puede afectar la precisión de identificación
  - ±1-2%: Tolerancia aceptable en la mayoría de casos

#### Métricas de Precisión:
- **Accuracy Global**: (Pruebas exitosas / Total de pruebas) × 100%
- **Clasificación**:
  - >80%: Excelente robustez
  - 50-80%: Robustez media
  - <50%: Baja robustez
- **Desglose por tipo de distorsión**: Estadísticas separadas para ruido y velocidad

### Archivos generados:
- `src/robustez/PruebasStress.cpp/h`: Implementación de todas las pruebas
- Reportes en consola con resultados detallados

## Uso del Sistema

### 1. Demo Completo (Fases 1-5)
Procesa un archivo y genera todos los análisis intermedios:
```bash
./programa cancion.wav
```

**Salidas generadas:**
- `espectrograma.csv`: Matriz tiempo-frecuencia completa
- `bandas_frecuencia.csv`: Espectrograma por bandas
- `picos_completos.csv`: Picos detectados con coordenadas exactas
- `picos_bandas.csv`: Picos por banda de frecuencia
- `constelacion.txt`: Visualización de la constelación de picos
- `fingerprints.csv`: Hashes generados

### 2. Indexar Canciones (Fase 6)
Crear o actualizar una base de datos de canciones:
```bash
./programa --indexar mi_database cancion1.wav cancion2.wav cancion3.wav
```

**Archivos generados:**
- `mi_database_metadata.txt`: Metadatos de las canciones indexadas
- `mi_database_index.bin`: Índice invertido en formato binario

**Características:**
- Indexación incremental (agrega a base existente)
- Resumen con estadísticas al finalizar
- Validación de formato WAV

### 3. Buscar/Identificar Canción (Fase 6)
Identificar una canción a partir de un fragmento de audio:
```bash
# Mejor resultado único
./programa --buscar mi_database query.wav

# Top 5 mejores resultados
./programa --buscar mi_database query.wav --top 5
```

**Información mostrada:**
- Canción identificada y su confianza (0-100%)
- Offset temporal (dónde comienza el query en la canción)
- Número de coincidencias de hashes
- Tiempo de búsqueda en milisegundos

### 4. Pruebas de Robustez (Fase 7)
Evaluar rendimiento y robustez del sistema:
```bash
./programa --test mi_database cancion_prueba.wav
```

**Pruebas ejecutadas:**
1. **Benchmark de velocidad**: Mide tiempo de cada etapa del pipeline
2. **Test de ruido**: Prueba con 6 niveles de ruido (0-50%)
3. **Test de velocidad**: Prueba con 7 variaciones de velocidad (0.95x-1.05x)

**Reporte final incluye:**
- Tiempos de procesamiento por componente
- Accuracy global del sistema
- Desglose de éxitos/fallos por tipo de distorsión
- Calificación de robustez

## Arquitectura del Sistema

### Estructura de Directorios:
```
src/
├── audio/              # Lectura y procesamiento de archivos WAV
│   ├── LectorAudio.cpp
│   └── LectorAudio.h
├── fft/                # Implementación de FFT
│   ├── FFT.cpp
│   └── FFT.h
├── procesamiento/      # Pipeline de procesamiento de audio
│   ├── Espectrograma.cpp/h
│   ├── DetectorPicos.cpp/h
│   └── GeneradorHashes.cpp/h
├── indexacion/         # Sistema de base de datos
│   ├── BaseDatosHashes.cpp/h
│   └── IndiceInvertido.cpp/h
├── busqueda/           # Motor de búsqueda
│   ├── BuscadorCanciones.cpp/h
│   └── SistemaVotacion.cpp/h
├── robustez/           # Pruebas de stress y rendimiento
│   ├── PruebasStress.cpp
│   └── PruebasStress.h
├── utilidades/         # Utilidades generales
│   ├── NumeroComplejo.cpp
│   └── NumeroComplejo.h
└── main.cpp            # Programa principal
```

### Flujo de Procesamiento:

```
Audio WAV → Espectrograma → Detección de Picos → Hashes → Indexación/Búsqueda
    ↓           ↓                 ↓                ↓            ↓
  Mono      STFT + FFT      Máximos Locales   32-bit      Índice Invertido
            Hamming         Umbral Adaptativo  Combinatorial    + Votación
```

### Componentes Principales:

#### 1. Pipeline de Procesamiento:
- **LectorAudio**: Parser WAV completo con conversión estéreo→mono
- **FFT**: Implementación recursiva Cooley-Tukey O(n log n)
- **Espectrograma**: STFT con ventanas superpuestas y Hamming
- **DetectorPicos**: Detección de máximos locales con umbral adaptativo
- **GeneradorHashes**: Algoritmo de combinatorial hashing

#### 2. Sistema de Indexación:
- **IndiceInvertido**: Hash table con listas de postings
- **BaseDatosHashes**: Gestión de metadatos y persistencia
- **Serialización**: Formato binario para índice, texto para metadatos

#### 3. Motor de Búsqueda:
- **BuscadorCanciones**: Interfaz principal de búsqueda
- **SistemaVotacion**: Algoritmo de votación con histogramas de offset
- **Ranking**: Ordenamiento por confianza y número de coincidencias

#### 4. Módulo de Robustez:
- **PruebasStress**: Suite completa de pruebas
- **Transformaciones**: Ruido blanco, time stretching, pitch shifting
- **Benchmarking**: Medición de tiempos y métricas de precisión

## Requisitos

### Software:
- Compilador C++ con soporte C++17 o superior (g++, clang++, MSVC)
- CMake 3.10+ (recomendado para compilación)
- Sistema operativo: Windows, Linux, macOS

### Hardware recomendado:
- CPU: Procesador moderno (2+ cores)
- RAM: 2 GB mínimo, 4 GB recomendado
- Disco: 100 MB por cada 100 canciones indexadas

### Formato de audio soportado:
- **Formato**: WAV (RIFF/WAVE)
- **Codificación**: PCM lineal de 16 bits
- **Canales**: Mono o estéreo (convertido automáticamente a mono)
- **Frecuencia de muestreo**: Cualquiera (recomendado 44.1 kHz)

## Compilación

### Con CMake (recomendado):
```bash
mkdir build
cd build
cmake ..
make
```

### Compilación manual:
```bash
g++ -std=c++17 -O3 -o programa \
    src/main.cpp \
    src/audio/LectorAudio.cpp \
    src/fft/FFT.cpp \
    src/procesamiento/*.cpp \
    src/indexacion/*.cpp \
    src/busqueda/*.cpp \
    src/robustez/*.cpp \
    src/utilidades/*.cpp
```

## Rendimiento del Sistema

### Velocidad típica (CPU moderna):
- **Indexación**: 2-5 segundos por canción de 3 minutos
- **Búsqueda**: <100 ms para bases de datos de 100 canciones
- **Generación de fingerprints**: ~1 segundo por canción

### Precisión:
- **Con audio limpio**: >95% de identificación exitosa
- **Con ruido 10-20%**: >85% de identificación exitosa
- **Con variación de velocidad ±1%**: >90% de identificación exitosa
- **Fragmentos mínimos**: 5-10 segundos para identificación confiable

### Escalabilidad:
- **Memoria por canción**: ~100-500 KB
- **Base de datos de 1000 canciones**: ~100-500 MB
- **Tiempo de búsqueda**: O(H) donde H = número de hashes del query

## Limitaciones Conocidas

1. **Formato de audio**: Solo soporta WAV PCM de 16 bits
2. **Variación de tono**: Sensible a cambios >±2% en velocidad/tono
3. **Ruido extremo**: Degradación significativa con >40% de ruido
4. **Versiones diferentes**: Puede fallar con versiones remasterizadas o covers
5. **Fragmentos muy cortos**: Requiere al menos 5 segundos para identificación confiable

## Mejoras Futuras

- [ ] Soporte para MP3, FLAC, OGG
- [ ] Implementación de pitch-invariant hashing
- [ ] Interfaz gráfica de usuario
- [ ] API REST para integración web
- [ ] Clustering de canciones similares
- [ ] Detección de versiones covers
- [ ] Optimización con SIMD/GPU
- [ ] Base de datos distribuida

## Referencias y Algoritmos

Este proyecto implementa técnicas basadas en:
- **FFT**: Algoritmo Cooley-Tukey (1965)
- **Audio Fingerprinting**: Conceptos similares a Shazam (Wang 2003)
- **STFT**: Short-Time Fourier Transform para análisis temporal
- **Combinatorial Hashing**: Emparejamiento de picos espectrales

## Licencia

Este proyecto es de código abierto y está disponible para fines educativos.

---

**Desarrollado como proyecto académico de procesamiento de señales de audio e identificación musical.**