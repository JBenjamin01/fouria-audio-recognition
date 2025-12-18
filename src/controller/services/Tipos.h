#ifndef APP_TIPOS_H
#define APP_TIPOS_H

#include <string>
#include <vector>
#include "../../model/procesamiento/GeneradorHashes.h"

struct RegistroCancion {
    std::string nombreCancion;
    std::string rutaArchivo;
    double duracion = 0.0;
    std::vector<GeneradorHashes::Hash> hashes;
};

#endif