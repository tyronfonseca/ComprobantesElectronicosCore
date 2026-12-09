#include <gtest/gtest.h>
#include <cstdint>
#include <random>
#include <regex>
#include <string>
#include <vector>
#include <json.hpp>
#include "../support/Fixtures.h"
#include "cec/domain/Money.h"
#include "cec/mensaje/MensajeReceptor.h"

/*
 * Pruebas de propiedades: datos generados con una semilla fija (reproducibles) y propiedades que deben cumplirse para
 * cualquiera de ellos: el dinero no pierde dígitos, los totales cuadran entre sí, la vista previa coincide con el
 * proceso y el XML no depende de cómo venga escrito el JSON.
 */

using cec::domain::Money;

namespace {

constexpr int kIteraciones = 400;

std::string aTexto(int64_t escalado) { return Money::fromScaled(escalado).toString(5); }

#ifdef __SIZEOF_INT128__
// Referencia independiente: a * b / 100000 redondeado half-up alejado de cero.
bool referenciaMultiplicar(int64_t a, int64_t b, int64_t& out) {
    const __int128 p = static_cast<__int128>(a) * b;
    const __int128 mitad = p >= 0 ? 50000 : -50000;
    const __int128 r = (p + mitad) / 100000;
    if (r > INT64_MAX || r < INT64_MIN) return false;
    out = static_cast<int64_t>(r);
    return true;
}
#endif

} // namespace

// ── Dinero ─────────────────────────────────────────────────────────────────────────────────────

TEST(PropiedadesMoney, TextoYValorEscaladoSeConviertenSinPerdidaDeDigitos) {
    std::mt19937_64 rng(20261015);
    std::uniform_int_distribution<int64_t> dist(-90000000000000000LL, 90000000000000000LL);
    for (int i = 0; i < 5000; ++i) {
        const int64_t v = dist(rng) >> (rng() % 40); // mezcla magnitudes
        const Money m = Money::fromScaled(v);
        EXPECT_EQ(Money::fromString(m.toString(5)).scaledValue(), v) << m.toString(5);
    }
}

TEST(PropiedadesMoney, SumarYRestarSonInversos) {
    std::mt19937_64 rng(7);
    std::uniform_int_distribution<int64_t> dist(-4000000000000000000LL, 4000000000000000000LL);
    for (int i = 0; i < 5000; ++i) {
        const Money a = Money::fromScaled(dist(rng));
        const Money b = Money::fromScaled(dist(rng));
        EXPECT_EQ(((a + b) - b).scaledValue(), a.scaledValue());
        EXPECT_EQ((a + b).scaledValue(), (b + a).scaledValue());
    }
}

TEST(PropiedadesMoney, SumarQueDesbordaLanzaEnVezDeDarVueltaAlContador) {
    const Money maximo = Money::fromScaled(INT64_MAX);
    EXPECT_THROW(maximo + Money::fromScaled(1), std::exception);
    EXPECT_THROW(Money::fromScaled(INT64_MIN) - Money::fromScaled(1), std::exception);
}

#ifdef __SIZEOF_INT128__
TEST(PropiedadesMoney, MultiplicarCoincideConLaReferenciaDe128Bits) {
    std::mt19937_64 rng(99);
    for (int i = 0; i < 20000; ++i) {
        const int64_t a = static_cast<int64_t>(rng()) >> (rng() % 60);
        const int64_t b = static_cast<int64_t>(rng()) >> (rng() % 60);
        int64_t esperado = 0;
        const bool cabe = referenciaMultiplicar(a, b, esperado);
        if (cabe) {
            EXPECT_EQ(Money::fromScaled(a).multiplyScaled(b).scaledValue(), esperado) << a << " x " << b;
        } else {
            EXPECT_THROW(Money::fromScaled(a).multiplyScaled(b), std::exception) << a << " x " << b;
        }
    }
}
#endif

// ── Comprobantes generados ─────────────────────────────────────────────────────────────────────

namespace {

struct Generador {
    std::mt19937_64 rng;
    explicit Generador(uint64_t semilla) : rng(semilla) {}

    int64_t entre(int64_t a, int64_t b) { return a + static_cast<int64_t>(rng() % static_cast<uint64_t>(b - a + 1)); }

    std::string decimal(int64_t maxEntero, int decimales) {
        const int64_t escala = [&] { int64_t e = 1; for (int i = 0; i < decimales; ++i) e *= 10; return e; }();
        const int64_t v = entre(1, maxEntero * escala);
        return aTexto(v * (100000 / escala));
    }

    cec::parsing::ComprobanteRequestDTO factura() {
        auto req = fixtures::request("fe_servicios");
        const auto base = req.detalleServicio.at(0);
        req.detalleServicio.clear();
        const int lineas = static_cast<int>(entre(1, 6));
        static const char* tarifas[] = {"08", "02", "04"};
        for (int i = 0; i < lineas; ++i) {
            auto l = base;
            l.numeroLinea = i + 1;
            const bool servicio = entre(0, 1) == 0;
            l.codigoCABYS = servicio ? "8314100000200" : "4523000000000";
            l.unidadMedida = servicio ? "Sp" : "Unid";
            l.cantidad = decimal(50, static_cast<int>(entre(0, 3)));
            l.precioUnitario = decimal(500000, static_cast<int>(entre(0, 5)));
            l.impuestos = {{"01", "", tarifas[entre(0, 2)], "", "", std::nullopt, ""}};
            l.descuentos.clear();
            if (entre(0, 2) == 0) {
                // Un descuento de hasta el 10 % del monto de la línea, redondeado hacia abajo a 2 decimales.
                const Money monto = Money::fromString(l.cantidad).multiplyScaled(Money::fromString(l.precioUnitario).scaledValue());
                const int64_t tope = monto.scaledValue() / 10 / 1000 * 1000;
                if (tope > 0) l.descuentos.push_back({aTexto(entre(1, tope / 1000) * 1000), "07", "", ""});
            }
            req.detalleServicio.push_back(l);
        }
        return req;
    }
};

std::vector<std::string> todos(const std::string& xml, const std::string& etiqueta) {
    std::vector<std::string> out;
    const std::regex re("<" + etiqueta + ">([^<]*)</" + etiqueta + ">");
    for (std::sregex_iterator it(xml.begin(), xml.end(), re), fin; it != fin; ++it) out.push_back((*it)[1]);
    return out;
}

Money suma(const std::vector<std::string>& valores) {
    Money total;
    for (const auto& v : valores) total += Money::fromString(v);
    return total;
}

} // namespace

TEST(PropiedadesComprobante, LosTotalesDeFacturasAleatoriasCuadranEntreSi) {
    Generador gen(20261015);
    for (int i = 0; i < kIteraciones; ++i) {
        const auto req = gen.factura();
        const auto res = fixtures::procesar(req);
        ASSERT_TRUE(res.isSuccess) << "iteración " << i << "\n" << fixtures::diagnosticos(res);
        const auto& t = res.comprobante->resumen;

        // Totales del resumen entre sí
        EXPECT_EQ((t.totalGravado + t.totalExento + t.totalExonerado + t.totalNoSujeto).scaledValue(), t.totalVenta.scaledValue()) << i;
        EXPECT_EQ((t.totalServiciosGravados + t.totalMercanciasGravadas).scaledValue(), t.totalGravado.scaledValue()) << i;
        EXPECT_EQ((t.totalVenta - t.totalDescuentos).scaledValue(), t.totalVentaNeta.scaledValue()) << i;
        EXPECT_EQ((t.totalVentaNeta + t.totalImpuesto + t.totalOtrosCargos - t.totalIvaDevuelto).scaledValue(), t.totalComprobante.scaledValue()) << i;

        // Resumen contra líneas (el XML es lo que ve Hacienda)
        EXPECT_EQ(suma(todos(res.xml, "MontoTotal")).scaledValue(), t.totalVenta.scaledValue()) << i;
        EXPECT_EQ(suma(todos(res.xml, "MontoTotalLinea")).scaledValue(), t.totalComprobante.scaledValue()) << i;
        EXPECT_EQ(suma(todos(res.xml, "ImpuestoNeto")).scaledValue(), t.totalImpuesto.scaledValue()) << i;

        // El único medio de pago recibe el total
        EXPECT_EQ(fixtures::valorXml(res.xml, "TotalMedioPago"), t.totalComprobante.toString(5)) << i;
    }
}

TEST(PropiedadesComprobante, LaVistaPreviaDaLosMismosTotalesQueElProceso) {
    Generador gen(424242);
    for (int i = 0; i < kIteraciones / 4; ++i) {
        const auto req = gen.factura();
        const auto proceso = fixtures::procesar(req);
        const auto vista = cec::service::ComprobanteService::calcular(req, fixtures::motor());
        ASSERT_TRUE(proceso.isSuccess) << fixtures::diagnosticos(proceso);
        ASSERT_TRUE(vista.comprobante.has_value()) << fixtures::diagnosticos(vista);
        EXPECT_EQ(vista.comprobante->resumen.totalComprobante.scaledValue(), proceso.comprobante->resumen.totalComprobante.scaledValue()) << i;
        EXPECT_EQ(vista.comprobante->resumen.totalImpuesto.scaledValue(), proceso.comprobante->resumen.totalImpuesto.scaledValue()) << i;
        EXPECT_TRUE(vista.xml.empty());
    }
}

TEST(PropiedadesComprobante, ProcesarDosVecesDaElMismoXml) {
    Generador gen(5);
    for (int i = 0; i < 50; ++i) {
        const auto req = gen.factura();
        EXPECT_EQ(fixtures::procesar(req).xml, fixtures::procesar(req).xml) << i;
    }
}

TEST(PropiedadesComprobante, ElXmlGeneradoSeLeeComoComprobanteRecibido) {
    Generador gen(77);
    for (int i = 0; i < 50; ++i) {
        const auto req = gen.factura();
        const auto res = fixtures::procesar(req);
        ASSERT_TRUE(res.isSuccess);
        const auto [c, diags] = cec::mensaje::leerComprobante(res.xml);
        EXPECT_EQ(c.tipoDocumento, "01");
        EXPECT_EQ(c.clave, req.clave);
        EXPECT_EQ(c.numeroConsecutivo, req.numeroConsecutivo);
        EXPECT_EQ(c.totalComprobante, res.comprobante->resumen.totalComprobante.toString(5));
        EXPECT_EQ(c.totalImpuesto, res.comprobante->resumen.totalImpuesto.toString(5));
        EXPECT_FALSE(c.firmado);
    }
}

// ── El XML no depende de cómo venga escrito el JSON ────────────────────────────────────────────

class PropiedadesJson : public ::testing::TestWithParam<std::string> {};

TEST_P(PropiedadesJson, ElOrdenDeLasClavesYLosEspaciosNoCambianElXml) {
    const std::string original = fixtures::requestJson(GetParam());
    const auto referencia = fixtures::procesar(cec::codec::JsonCodec::decodeRequest(original));
    ASSERT_TRUE(referencia.isSuccess) << fixtures::diagnosticos(referencia);

    const auto j = nlohmann::json::parse(original);
    // nlohmann ordena las claves alfabéticamente al volcar: el orden del texto cambia por completo.
    for (const std::string& texto : {j.dump(), j.dump(2), j.dump(-1, ' ', true)}) {
        const auto res = fixtures::procesar(cec::codec::JsonCodec::decodeRequest(texto));
        ASSERT_TRUE(res.isSuccess) << fixtures::diagnosticos(res);
        EXPECT_EQ(res.xml, referencia.xml);
    }
}

TEST_P(PropiedadesJson, UnaClaveDesconocidaNoCambiaElXml) {
    const std::string original = fixtures::requestJson(GetParam());
    const auto referencia = fixtures::procesar(cec::codec::JsonCodec::decodeRequest(original));
    ASSERT_TRUE(referencia.isSuccess);

    auto j = nlohmann::json::parse(original);
    j["campoQueNoExiste"] = "x";
    const auto res = fixtures::procesar(cec::codec::JsonCodec::decodeRequest(j.dump()));
    EXPECT_EQ(res.xml, referencia.xml) << fixtures::diagnosticos(res);
}

INSTANTIATE_TEST_SUITE_P(Golden, PropiedadesJson,
    ::testing::Values("fe_servicios", "fe_completa", "fe_surtido", "fe_usd", "fe_vehiculo_vin", "te", "nc", "nd", "fec",
                      "fee", "rep", "fe_exoneracion_parcial", "fe_iva_bienes_usados", "fe_impuesto_combustible",
                      "fe_impuesto_alcohol", "fe_impuesto_bebida", "fe_salud_tarjeta", "fe_iva_devuelto_mixta",
                      "fe_redondeo_decimales", "fe_descuentos_multiples", "rep_varias_lineas", "nc_referencia_fee"),
    [](const auto& info) { return info.param; });
