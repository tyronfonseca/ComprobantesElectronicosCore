#pragma once
// Pruebas de reglas dirigidas por tabla: cada caso parte de un comprobante válido (golden), cambia un dato y verifica
// el código del diagnóstico, su severidad y, si se indica, su ruta en el request.
#include <functional>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "Fixtures.h"

namespace fixtures {

using Mutacion = std::function<void(ComprobanteRequestDTO&)>;

struct CasoRegla {
    std::string nombre;
    std::string base;      // caso golden de partida
    Mutacion muta;
    std::string codigo;    // diagnóstico esperado
    std::string ruta;      // ruta esperada (vacía: no se comprueba)
    bool advertencia = false; // true: el diagnóstico es una advertencia y no impide el éxito
};

inline std::string nombreSeguro(const std::string& s, size_t indice) {
    std::string r = "C" + std::to_string(indice) + "_";
    for (unsigned char c : s) r += std::isalnum(c) ? static_cast<char>(c) : '_';
    return r.substr(0, 60);
}

inline void verificarCaso(const CasoRegla& c) {
    auto req = request(c.base);
    c.muta(req);
    const auto res = procesar(req);
    const cec::domain::Diagnostic* d = nullptr;
    for (const auto& x : res.diagnostics.items()) {
        if (x.code == c.codigo) { d = &x; break; }
    }
    ASSERT_NE(d, nullptr) << "Se esperaba " << c.codigo << "; hubo:\n" << diagnosticos(res);
    if (!c.ruta.empty()) EXPECT_EQ(d->path, c.ruta);
    EXPECT_FALSE(d->message.empty());
    if (c.advertencia) {
        EXPECT_EQ(d->severity, cec::domain::DiagnosticSeverity::Warning);
    } else {
        EXPECT_EQ(d->severity, cec::domain::DiagnosticSeverity::Error);
        EXPECT_FALSE(res.isSuccess);
        EXPECT_TRUE(res.xml.empty()) << "un comprobante con errores no debe producir XML";
    }
}

} // namespace fixtures

/// Una tabla de casos con su propia suite: cada caso es una prueba con el nombre del caso.
#define CEC_TABLA_REGLAS(Nombre, funcionCasos)                                                          \
    class Nombre : public ::testing::TestWithParam<::fixtures::CasoRegla> {};                           \
    TEST_P(Nombre, ProduceElDiagnosticoEsperado) { ::fixtures::verificarCaso(GetParam()); }             \
    INSTANTIATE_TEST_SUITE_P(Tabla, Nombre, ::testing::ValuesIn(funcionCasos()),                         \
        [](const ::testing::TestParamInfo<::fixtures::CasoRegla>& info) {                               \
            return ::fixtures::nombreSeguro(info.param.nombre, info.index);                             \
        })
