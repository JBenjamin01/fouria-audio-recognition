cmake_minimum_required(VERSION 3.10)
project(Fouria)

set(CMAKE_CXX_STANDARD 17)

# Qt GUI settings
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Detecta Qt6 primero, si no está usa Qt5
set(QT_PACKAGE "")
find_package(Qt6 COMPONENTS Widgets Multimedia QUIET)
if(Qt6_FOUND)
    set(QT_PACKAGE Qt6)
else()
    find_package(Qt5 COMPONENTS Widgets Multimedia REQUIRED)
    set(QT_PACKAGE Qt5)
endif()

# ============================================
# ESTRUCTURA MVC
# ============================================

# Core: Utilidades comunes
set(CORE_SOURCES
    src/core/utilidades/NumeroComplejo.cpp
    src/core/robustez/PruebasStress.cpp
)

# Modelo: Lógica de negocio
set(MODEL_SOURCES
    src/model/audio/LectorAudio.cpp
    src/model/fft/FFT.cpp
    src/model/procesamiento/Espectrograma.cpp
    src/model/procesamiento/DetectorPicos.cpp
    src/model/procesamiento/GeneradorHashes.cpp
    src/model/indexacion/IndiceInvertido.cpp
    src/model/indexacion/BaseDatosHashes.cpp
    src/model/busqueda/SistemaVotacion.cpp
    src/model/busqueda/BuscadorCanciones.cpp
)

# Controlador: Servicios y Factory
set(CONTROLLER_SOURCES
    src/controller/services/ServiciosAudio.cpp
)

# Vista: Interfaz gráfica (GUI principal)
set(VIEW_SOURCES
    src/view/components/AppWindow.cpp
    src/view/components/main_gui.cpp
)

# ============================================
# EJECUTABLE PRINCIPAL (GUI)
# ============================================
add_executable(fouria
    ${CORE_SOURCES}
    ${MODEL_SOURCES}
    ${CONTROLLER_SOURCES}
    ${VIEW_SOURCES}
)

target_include_directories(fouria PRIVATE src)
target_link_libraries(fouria PRIVATE ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::Multimedia)

# ============================================
# EJECUTABLE CLI (Opcional - para testing)
# ============================================
# Descomenta si necesitas el ejecutable de consola
# add_executable(fouria_cli
#     src/main.cpp
#     ${CORE_SOURCES}
#     ${MODEL_SOURCES}
#     ${CONTROLLER_SOURCES}
# )
# target_include_directories(fouria_cli PRIVATE src)
