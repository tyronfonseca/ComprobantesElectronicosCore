#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <json.hpp>
#include "../support/Fixtures.h"
#include "cec/c_api/cec_c_api.h"

/*
 * Límites y carga: el máximo de líneas, textos multibyte en el borde de su longitud, JSON muy grande o muy anidado.
 * Los tiempos son cotas holgadas que detectan un costo cuadrático, no mediciones de rendimiento.
 */

namespace {

using Reloj = std::chrono::steady_clock;

double segundos(Reloj::time_point desde) {
    return std::chrono::duration<double>(Reloj::now() - desde).count();
}

std::string repetir(const std::string& s, size_t n) {
    std::string out;
    out.reserve(s.size() * n);
    for (size_t i = 0; i < n; ++i) out += s;
    return out;
}

cec::parsing::ComprobanteRequestDTO conLineas(size_t n) {
    auto req = fixtures::request("fe_servicios");
    const auto base = req.detalleServicio.at(0);
    req.detalleServicio.clear();
    for (size_t i = 0; i < n; ++i) {
        auto l = base;
        l.numeroLinea = static_cast<int>(i + 1);
        l.precioUnitario = "1000";
        req.detalleServicio.push_back(l);
    }
    return req;
}

struct Liberar {
    cec_result* r = nullptr;
    ~Liberar() { cec_result_free(r); }
};

} // namespace

TEST(Limites, MilLineasSeProcesanYMilUnaSeRechazan) {
    const auto inicio = Reloj::now();
    const auto res = fixtures::procesar(conLineas(1000));
    EXPECT_TRUE(res.isSuccess) << fixtures::diagnosticos(res);
    EXPECT_EQ(res.comprobante->resumen.totalVenta.toString(2), "1000000.00");
    EXPECT_EQ(res.comprobante->resumen.totalImpuesto.toString(2), "130000.00");
    EXPECT_LT(segundos(inicio), 10.0);

    const auto exceso = fixtures::procesar(conLineas(1001));
    EXPECT_FALSE(exceso.isSuccess);
    EXPECT_TRUE(fixtures::tiene(exceso, "RULE_MAX_LINEAS_EXCEEDED")) << fixtures::diagnosticos(exceso);
}

TEST(Limites, MilLineasPasanPorLaApiDeCComoJson) {
    auto j = nlohmann::json::parse(fixtures::requestJson("fe_servicios"));
    const auto linea = j["detalleServicio"][0];
    j["detalleServicio"] = nlohmann::json::array();
    for (int i = 1; i <= 1000; ++i) {
        auto l = linea;
        l["numeroLinea"] = i;
        j["detalleServicio"].push_back(l);
    }
    const std::string json = j.dump();
    const auto inicio = Reloj::now();
    Liberar r;
    ASSERT_EQ(cec_calcular_json(reinterpret_cast<const uint8_t*>(json.data()), json.size(), &r.r), CEC_STATUS_OK);
    EXPECT_LT(segundos(inicio), 10.0);
    cec_resumen_totales_c t{};
    ASSERT_EQ(cec_result_totales(r.r, &t), CEC_STATUS_OK);
    EXPECT_GT(t.totalComprobante, 0);
}

TEST(Limites, UnTextoMultibyteSeCuentaEnCaracteresNoEnBytes) {
    // El detalle admite 200 caracteres: 200 'ñ' son 400 bytes y deben aceptarse; 201 no.
    for (const char* caracter : {"ñ", "€", "😀"}) {
        auto req = fixtures::request("fe_servicios");
        req.detalleServicio[0].detalle = repetir(caracter, 200);
        EXPECT_TRUE(fixtures::procesar(req).isSuccess) << caracter;
        req.detalleServicio[0].detalle = repetir(caracter, 201);
        const auto res = fixtures::procesar(req);
        EXPECT_TRUE(fixtures::tiene(res, "RULE_LINEA_DESC_EMPTY")) << caracter;
    }
}

TEST(Limites, UnJsonGrandeConTextosLargosDaDiagnosticosSinCostoCuadratico) {
    auto j = nlohmann::json::parse(fixtures::requestJson("fe_servicios"));
    const auto linea = j["detalleServicio"][0];
    j["detalleServicio"] = nlohmann::json::array();
    for (int i = 1; i <= 1000; ++i) {
        auto l = linea;
        l["numeroLinea"] = i;
        l["detalle"] = std::string(4000, 'x'); // 4 MB en total; el máximo permitido es 200
        j["detalleServicio"].push_back(l);
    }
    const std::string json = j.dump();
    ASSERT_GT(json.size(), 4000u * 1000);
    ASSERT_LT(json.size(), 10u * 1024 * 1024);
    const auto inicio = Reloj::now();
    const auto res = fixtures::procesar(cec::codec::JsonCodec::decodeRequest(json));
    EXPECT_LT(segundos(inicio), 10.0);
    EXPECT_FALSE(res.isSuccess);
    EXPECT_TRUE(fixtures::tiene(res, "RULE_LINEA_DESC_EMPTY"));
}

TEST(Limites, UnJsonMuyAnidadoNoDesbordaLaPila) {
    for (const std::string& abre : {std::string("["), std::string("{\"a\":")}) {
        const size_t profundidad = 300000;
        std::string json = repetir(abre, profundidad) + "1" + repetir(abre == "[" ? "]" : "}", profundidad);
        Liberar r;
        ASSERT_EQ(cec_build_json(reinterpret_cast<const uint8_t*>(json.data()), json.size(), &r.r), CEC_STATUS_OK);
        int32_t ok = 1;
        ASSERT_EQ(cec_result_is_success(r.r, &ok), CEC_STATUS_OK);
        EXPECT_EQ(ok, 0);
    }
}

TEST(Limites, UnJsonTruncadoEnCualquierPuntoNuncaLanza) {
    const std::string json = fixtures::requestJson("fe_completa");
    for (size_t corte = 0; corte < json.size(); corte += 7) {
        const std::string parcial = json.substr(0, corte);
        Liberar r;
        const auto st = cec_build_json(reinterpret_cast<const uint8_t*>(parcial.data()), parcial.size(), &r.r);
        if (corte == 0) {
            EXPECT_EQ(st, CEC_STATUS_ERR_SIZE_LIMIT);
        } else {
            ASSERT_EQ(st, CEC_STATUS_OK) << "corte " << corte << ": " << json.substr(corte > 40 ? corte - 40 : 0, 60);
            int32_t ok = 1;
            cec_result_is_success(r.r, &ok);
            EXPECT_EQ(ok, 0) << corte;
        }
    }
}

TEST(Limites, MilVinPorLineaSeAceptanYMilUnoSeRechazan) {
    auto req = fixtures::request("fe_vehiculo_vin");
    std::vector<std::string> vins;
    for (int i = 0; i < 1000; ++i) vins.push_back("VIN" + std::to_string(100000 + i));
    req.detalleServicio[0].numerosVINoSerie = vins;
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_VIN_MAX_EXCEEDED"));
    vins.push_back("VIN999999");
    req.detalleServicio[0].numerosVINoSerie = vins;
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_VIN_MAX_EXCEEDED"));
}

TEST(Limites, UnMensajeReceptorJsonCortadoEnMedioDeUnCaracterMultibyteNoLanza) {
    const std::string json = R"({"clave": "x", "detalleMensaje": "Rechazo por devolución del envío"})";
    for (size_t corte = 1; corte < json.size(); ++corte) {
        const std::string parcial = json.substr(0, corte);
        Liberar r;
        ASSERT_EQ(cec_mensaje_receptor_json(reinterpret_cast<const uint8_t*>(parcial.data()), parcial.size(), &r.r), CEC_STATUS_OK) << corte;
    }
}
