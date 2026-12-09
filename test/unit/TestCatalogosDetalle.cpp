#include <gtest/gtest.h>
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "cec/common/Catalogos.h"
#include "cec/common/DivisionTerritorial.h"
#include "cec/common/FormasFarmaceuticas.h"
#include "cec/common/Monedas.h"
#include "cec/common/UnidadesMedida.h"

/*
 * Catálogos oficiales y división territorial a fondo: totales, coherencia entre las formas de acceso (listados, acceso
 * por índice, validación y nombres), códigos únicos y bordes de las consultas.
 */

using namespace cec::common;

// ── División territorial ─────────────────────────────────────────────────────────────────────────

TEST(DivisionTerritorialDetalle, ElArbolCompletoTieneLosTotalesOficiales) {
    uint32_t cantones = 0, distritos = 0, barrios = 0;
    for (const auto& p : DivisionTerritorial::ListarProvincias()) {
        for (const auto& c : DivisionTerritorial::ListarCantones(p.codigo)) {
            ++cantones;
            for (const auto& d : DivisionTerritorial::ListarDistritos(p.codigo, c.codigo)) {
                ++distritos;
                barrios += static_cast<uint32_t>(DivisionTerritorial::ListarBarrios(p.codigo, c.codigo, d.codigo).size());
            }
        }
    }
    EXPECT_EQ(DivisionTerritorial::ListarProvincias().size(), 7u);
    EXPECT_EQ(cantones, 84u);
    EXPECT_EQ(distritos, 492u);
    EXPECT_EQ(barrios, 7087u);
}

TEST(DivisionTerritorialDetalle, LosTotalesCoincidenConLosListados) {
    EXPECT_EQ(DivisionTerritorial::TotalProvincias(), DivisionTerritorial::ListarProvincias().size());
    for (const auto& p : DivisionTerritorial::ListarProvincias()) {
        EXPECT_EQ(DivisionTerritorial::TotalCantones(p.codigo), DivisionTerritorial::ListarCantones(p.codigo).size());
        for (const auto& c : DivisionTerritorial::ListarCantones(p.codigo)) {
            EXPECT_EQ(DivisionTerritorial::TotalDistritos(p.codigo, c.codigo), DivisionTerritorial::ListarDistritos(p.codigo, c.codigo).size());
            for (const auto& d : DivisionTerritorial::ListarDistritos(p.codigo, c.codigo)) {
                EXPECT_EQ(DivisionTerritorial::TotalBarrios(p.codigo, c.codigo, d.codigo),
                          DivisionTerritorial::ListarBarrios(p.codigo, c.codigo, d.codigo).size());
            }
        }
    }
}

TEST(DivisionTerritorialDetalle, ElAccesoPorIndiceDaLoMismoQueElListado) {
    const auto provincias = DivisionTerritorial::ListarProvincias();
    for (uint32_t i = 0; i < provincias.size(); ++i) {
        EntradaTerritorial e{};
        ASSERT_TRUE(DivisionTerritorial::ProvinciaPorIndice(i, e));
        EXPECT_EQ(e.codigo, provincias[i].codigo);
        EXPECT_EQ(e.nombre, provincias[i].nombre);
    }
    const auto p = provincias.front().codigo;
    const auto cantones = DivisionTerritorial::ListarCantones(p);
    for (uint32_t i = 0; i < cantones.size(); ++i) {
        EntradaTerritorial e{};
        ASSERT_TRUE(DivisionTerritorial::CantonPorIndice(p, i, e));
        EXPECT_EQ(e.codigo, cantones[i].codigo);
        const auto distritos = DivisionTerritorial::ListarDistritos(p, e.codigo);
        for (uint32_t j = 0; j < distritos.size(); ++j) {
            EntradaTerritorial d{};
            ASSERT_TRUE(DivisionTerritorial::DistritoPorIndice(p, e.codigo, j, d));
            EXPECT_EQ(d.codigo, distritos[j].codigo);
            const auto barrios = DivisionTerritorial::ListarBarrios(p, e.codigo, d.codigo);
            for (uint32_t k = 0; k < barrios.size(); ++k) {
                EntradaTerritorial b{};
                ASSERT_TRUE(DivisionTerritorial::BarrioPorIndice(p, e.codigo, d.codigo, k, b));
                EXPECT_EQ(b.codigo, barrios[k].codigo);
                EXPECT_EQ(b.nombre, barrios[k].nombre);
            }
        }
    }
}

TEST(DivisionTerritorialDetalle, UnIndiceFueraDeRangoNoEncuentraNada) {
    EntradaTerritorial e{255, "sin tocar"};
    EXPECT_FALSE(DivisionTerritorial::ProvinciaPorIndice(7, e));
    EXPECT_FALSE(DivisionTerritorial::ProvinciaPorIndice(0xFFFFFFFFu, e));
    EXPECT_FALSE(DivisionTerritorial::CantonPorIndice(1, 1000, e));
    EXPECT_FALSE(DivisionTerritorial::DistritoPorIndice(1, 1, 1000, e));
    EXPECT_FALSE(DivisionTerritorial::BarrioPorIndice(1, 1, 1, 100000, e));
    EXPECT_FALSE(DivisionTerritorial::CantonPorIndice(9, 0, e));
    EXPECT_EQ(DivisionTerritorial::TotalCantones(0), 0u);
    EXPECT_EQ(DivisionTerritorial::TotalCantones(8), 0u);
    EXPECT_EQ(DivisionTerritorial::TotalDistritos(1, 99), 0u);
    EXPECT_EQ(DivisionTerritorial::TotalBarrios(1, 1, 99), 0u);
}

TEST(DivisionTerritorialDetalle, TodoElementoDelArbolEsValidoYTieneNombre) {
    for (const auto& p : DivisionTerritorial::ListarProvincias()) {
        EXPECT_TRUE(DivisionTerritorial::EsProvinciaValida(p.codigo));
        EXPECT_FALSE(DivisionTerritorial::GetNombreProvincia(p.codigo).empty());
        for (const auto& c : DivisionTerritorial::ListarCantones(p.codigo)) {
            EXPECT_TRUE(DivisionTerritorial::EsCantonValido(p.codigo, c.codigo));
            EXPECT_FALSE(DivisionTerritorial::GetNombreCanton(p.codigo, c.codigo).empty());
            for (const auto& d : DivisionTerritorial::ListarDistritos(p.codigo, c.codigo)) {
                EXPECT_TRUE(DivisionTerritorial::EsDistritoValido(p.codigo, c.codigo, d.codigo));
                EXPECT_TRUE(DivisionTerritorial::EsUbicacionValida(p.codigo, c.codigo, d.codigo));
                EXPECT_FALSE(DivisionTerritorial::GetNombreDistrito(p.codigo, c.codigo, d.codigo).empty());
                for (const auto& b : DivisionTerritorial::ListarBarrios(p.codigo, c.codigo, d.codigo)) {
                    ASSERT_TRUE(DivisionTerritorial::EsBarrioValido(p.codigo, c.codigo, d.codigo, b.codigo));
                    EXPECT_FALSE(b.nombre.empty());
                }
            }
        }
    }
}

TEST(DivisionTerritorialDetalle, LosCodigosDeCadaNivelSonUnicos) {
    for (const auto& p : DivisionTerritorial::ListarProvincias()) {
        std::set<uint8_t> vistos;
        for (const auto& c : DivisionTerritorial::ListarCantones(p.codigo)) EXPECT_TRUE(vistos.insert(c.codigo).second) << int(p.codigo) << "/" << int(c.codigo);
    }
    std::set<uint8_t> provincias;
    for (const auto& p : DivisionTerritorial::ListarProvincias()) EXPECT_TRUE(provincias.insert(p.codigo).second);
}

TEST(DivisionTerritorialDetalle, LosCodigosInexistentesNoSonValidosNiTienenNombre) {
    EXPECT_FALSE(DivisionTerritorial::EsProvinciaValida(0));
    EXPECT_FALSE(DivisionTerritorial::EsProvinciaValida(8));
    EXPECT_FALSE(DivisionTerritorial::EsProvinciaValida(255));
    EXPECT_FALSE(DivisionTerritorial::EsCantonValido(1, 0));
    EXPECT_FALSE(DivisionTerritorial::EsCantonValido(1, 99));
    EXPECT_FALSE(DivisionTerritorial::EsCantonValido(0, 1));
    EXPECT_FALSE(DivisionTerritorial::EsDistritoValido(1, 1, 0));
    EXPECT_FALSE(DivisionTerritorial::EsDistritoValido(1, 1, 99));
    EXPECT_FALSE(DivisionTerritorial::EsDistritoValido(1, 99, 1));
    EXPECT_FALSE(DivisionTerritorial::EsBarrioValido(1, 1, 1, 0));
    EXPECT_FALSE(DivisionTerritorial::EsBarrioValido(1, 1, 1, 255));
    EXPECT_FALSE(DivisionTerritorial::EsUbicacionValida(1, 99, 1));
    EXPECT_TRUE(DivisionTerritorial::GetNombreProvincia(0).empty());
    EXPECT_TRUE(DivisionTerritorial::GetNombreCanton(1, 99).empty());
    EXPECT_TRUE(DivisionTerritorial::GetNombreDistrito(1, 1, 99).empty());
    EXPECT_TRUE(DivisionTerritorial::GetNombreBarrio(1, 1, 1, 255).empty());
    EXPECT_TRUE(DivisionTerritorial::GetNombreCompleto(1, 99, 1).empty());
    EXPECT_TRUE(DivisionTerritorial::ListarCantones(0).empty());
    EXPECT_TRUE(DivisionTerritorial::ListarDistritos(1, 99).empty());
    EXPECT_TRUE(DivisionTerritorial::ListarBarrios(1, 1, 99).empty());
}

TEST(DivisionTerritorialDetalle, ElNombreCompletoUneLosTresNiveles) {
    const auto completo = DivisionTerritorial::GetNombreCompleto(1, 1, 1);
    ASSERT_FALSE(completo.empty());
    EXPECT_NE(completo.find(std::string(DivisionTerritorial::GetNombreProvincia(1))), std::string::npos);
    EXPECT_NE(completo.find(std::string(DivisionTerritorial::GetNombreCanton(1, 1))), std::string::npos);
    EXPECT_NE(completo.find(std::string(DivisionTerritorial::GetNombreDistrito(1, 1, 1))), std::string::npos);
    EXPECT_EQ(std::count(completo.begin(), completo.end(), ','), 2);
}

TEST(DivisionTerritorialDetalle, ElCodigoPostalSeComponeYSeDescompone) {
    EXPECT_EQ(DivisionTerritorial::ComponerCodigoPostal(1, 1, 1, 1), 1010101u);
    EXPECT_EQ(DivisionTerritorial::ComponerCodigoPostal(7, 99, 99, 99), 7999999u);
    uint8_t p = 0, c = 0, d = 0, b = 0;
    ASSERT_TRUE(DivisionTerritorial::DescomponerCodigoPostal(4080301, p, c, d, b));
    EXPECT_EQ(int(p), 4);
    EXPECT_EQ(int(c), 8);
    EXPECT_EQ(int(d), 3);
    EXPECT_EQ(int(b), 1);
    EXPECT_FALSE(DivisionTerritorial::DescomponerCodigoPostal(0, p, c, d, b));          // provincia 0
    EXPECT_FALSE(DivisionTerritorial::DescomponerCodigoPostal(100000, p, c, d, b));     // provincia 0 (cabe en 6 dígitos)
    EXPECT_FALSE(DivisionTerritorial::DescomponerCodigoPostal(10000000, p, c, d, b));   // no cabe en 7 dígitos
    EXPECT_FALSE(DivisionTerritorial::DescomponerCodigoPostal(0xFFFFFFFFu, p, c, d, b));
}

TEST(DivisionTerritorialDetalle, ElCodigoPostalDeCadaBarrioSeValidaYDaSuNombre) {
    uint32_t revisados = 0;
    for (const auto& pr : DivisionTerritorial::ListarProvincias()) {
        for (const auto& c : DivisionTerritorial::ListarCantones(pr.codigo)) {
            for (const auto& d : DivisionTerritorial::ListarDistritos(pr.codigo, c.codigo)) {
                for (const auto& b : DivisionTerritorial::ListarBarrios(pr.codigo, c.codigo, d.codigo)) {
                    const auto cp = DivisionTerritorial::ComponerCodigoPostal(pr.codigo, c.codigo, d.codigo, b.codigo);
                    ASSERT_TRUE(DivisionTerritorial::EsBarrioValido(cp)) << cp;
                    ASSERT_EQ(DivisionTerritorial::GetNombreBarrio(cp), b.nombre) << cp;
                    uint8_t p2, c2, d2, b2;
                    ASSERT_TRUE(DivisionTerritorial::DescomponerCodigoPostal(cp, p2, c2, d2, b2));
                    ASSERT_EQ(std::make_tuple(p2, c2, d2, b2), std::make_tuple(pr.codigo, c.codigo, d.codigo, b.codigo));
                    ++revisados;
                }
            }
        }
    }
    EXPECT_EQ(revisados, 7087u);
    EXPECT_FALSE(DivisionTerritorial::EsBarrioValido(0u));
    EXPECT_FALSE(DivisionTerritorial::EsBarrioValido(9999999u));
    EXPECT_TRUE(DivisionTerritorial::GetNombreBarrio(0u).empty());
}

TEST(DivisionTerritorialDetalle, LosNombresEstanEnUtf8ValidoSinMojibake) {
    for (const auto& p : DivisionTerritorial::ListarProvincias()) {
        for (const auto& c : DivisionTerritorial::ListarCantones(p.codigo)) {
            const std::string n(c.nombre);
            EXPECT_EQ(n.find("\xC3\x83"), std::string::npos) << n;   // "Ã": UTF-8 leído como Latin-1
            EXPECT_EQ(n.find("\xEF\xBF\xBD"), std::string::npos) << n; // U+FFFD
        }
    }
}

// ── Catálogos de las notas del Anexo 1 ───────────────────────────────────────────────────────────

namespace {

std::vector<std::string> codigos(const std::vector<ElementoCatalogo>& c) {
    std::vector<std::string> r;
    for (const auto& e : c) r.push_back(e.codigo);
    return r;
}

} // namespace

TEST(CatalogosDetalle, CadaCatalogoTieneCodigosUnicosYDescripciones) {
    for (const auto& nombre : Catalogos::GetNombresCatalogos()) {
        const auto cat = Catalogos::GetPorNombre(nombre);
        ASSERT_FALSE(cat.empty()) << nombre;
        std::set<std::string> vistos;
        for (const auto& e : cat) {
            EXPECT_FALSE(e.codigo.empty()) << nombre;
            EXPECT_FALSE(e.descripcion.empty()) << nombre << ":" << e.codigo;
            EXPECT_TRUE(vistos.insert(e.codigo).second) << nombre << " repite " << e.codigo;
        }
    }
}

TEST(CatalogosDetalle, ElNombreDelCatalogoSeAceptaExactoOEnMinusculas) {
    EXPECT_FALSE(Catalogos::GetPorNombre("MediosPago").empty());
    EXPECT_FALSE(Catalogos::GetPorNombre("mediospago").empty());
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("MediosPago")), codigos(Catalogos::GetPorNombre("mediospago")));
    EXPECT_TRUE(Catalogos::GetPorNombre("MEDIOSPAGO").empty());
    EXPECT_TRUE(Catalogos::GetPorNombre("").empty());
    EXPECT_TRUE(Catalogos::GetPorNombre("NoExiste").empty());
    EXPECT_TRUE(Catalogos::GetPorNombre(" MediosPago").empty());
}

TEST(CatalogosDetalle, ElGetPorNombreDaLoMismoQueCadaGetEspecifico) {
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("CondicionesVenta")), codigos(Catalogos::GetCondicionesVenta()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TarifasIVA")), codigos(Catalogos::GetTarifasIVA()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposImpuesto")), codigos(Catalogos::GetTiposImpuesto()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposDescuento")), codigos(Catalogos::GetTiposDescuento()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposTransaccion")), codigos(Catalogos::GetTiposTransaccion()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposExoneracion")), codigos(Catalogos::GetTiposExoneracion()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("InstitucionesExoneracion")), codigos(Catalogos::GetInstitucionesExoneracion()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposOtrosCargos")), codigos(Catalogos::GetTiposOtrosCargos()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposDocumentoReferencia")), codigos(Catalogos::GetTiposDocumentoReferencia()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("CodigosReferencia")), codigos(Catalogos::GetCodigosReferencia()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposCodigoComercial")), codigos(Catalogos::GetTiposCodigoComercial()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("IVACobradoFabrica")), codigos(Catalogos::GetIVACobradoFabrica()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("TiposDocumento")), codigos(Catalogos::GetTiposDocumento()));
    EXPECT_EQ(codigos(Catalogos::GetPorNombre("FormasFarmaceuticas")), codigos(Catalogos::GetFormasFarmaceuticas()));
    EXPECT_EQ(Catalogos::GetNombresCatalogos().size(), 16u);
}

TEST(CatalogosDetalle, LosCodigosDeLasNotasSonLosDelAnexo) {
    EXPECT_EQ(codigos(Catalogos::GetMediosPago()), (std::vector<std::string>{"01", "02", "03", "04", "05", "06", "07", "99"}));
    EXPECT_EQ(codigos(Catalogos::GetTiposIdentificacion()), (std::vector<std::string>{"01", "02", "03", "04", "05", "06"}));
    EXPECT_EQ(codigos(Catalogos::GetTarifasIVA()), (std::vector<std::string>{"01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11"}));
    EXPECT_EQ(codigos(Catalogos::GetIVACobradoFabrica()), (std::vector<std::string>{"01", "02"}));
    EXPECT_EQ(codigos(Catalogos::GetTiposImpuesto()), (std::vector<std::string>{"01", "02", "03", "04", "05", "06", "07", "08", "12", "99"}));
    EXPECT_EQ(Catalogos::GetCondicionesVenta().size(), 16u);       // 01 a 15 y 99
    EXPECT_EQ(Catalogos::GetTiposDescuento().size(), 10u);          // 01 a 09 y 99
    EXPECT_EQ(Catalogos::GetTiposOtrosCargos().size(), 11u);        // 01 a 10 y 99
    EXPECT_EQ(Catalogos::GetTiposTransaccion().size(), 13u);        // 01 a 13
    EXPECT_EQ(Catalogos::GetInstitucionesExoneracion().size(), 13u);// 01 a 12 y 99
    EXPECT_EQ(Catalogos::GetTiposCodigoComercial().size(), 5u);     // 01 a 04 y 99
}

TEST(CatalogosDetalle, LosCodigosDeReferenciaIncluyenLosNuevosDelAnexo) {
    const auto codigosRef = codigos(Catalogos::GetCodigosReferencia());
    for (const char* c : {"01", "02", "04", "05", "06", "07", "08", "09", "10", "11", "12", "13", "14", "15", "16", "17", "99"}) {
        EXPECT_NE(std::find(codigosRef.begin(), codigosRef.end(), c), codigosRef.end()) << c;
    }
    EXPECT_EQ(std::find(codigosRef.begin(), codigosRef.end(), "03"), codigosRef.end()); // la 03 no existe en la nota 9
    const auto tipos = codigos(Catalogos::GetTiposDocumentoReferencia());
    for (const char* c : {"01", "09", "16", "17", "18", "19", "20", "99"}) {
        EXPECT_NE(std::find(tipos.begin(), tipos.end(), c), tipos.end()) << c;
    }
}

// ── Monedas, unidades de medida y formas farmacéuticas ───────────────────────────────────────────

TEST(MonedasDetalle, LosCodigosSonIsoDeTresLetrasMayusculasYUnicos) {
    std::set<std::string> vistos;
    for (const auto& m : Monedas::GetTodas()) {
        EXPECT_EQ(m.codigo.size(), 3u) << m.codigo;
        EXPECT_TRUE(std::all_of(m.codigo.begin(), m.codigo.end(), [](unsigned char c) { return c >= 'A' && c <= 'Z'; })) << m.codigo;
        EXPECT_FALSE(m.descripcion.empty()) << m.codigo;
        EXPECT_TRUE(vistos.insert(m.codigo).second) << m.codigo;
    }
    EXPECT_EQ(Monedas::GetTodas().size(), 168u);
}

TEST(MonedasDetalle, LaConsultaDistingueMayusculasYTrataLoDesconocido) {
    EXPECT_TRUE(Monedas::EsValida("CRC"));
    EXPECT_TRUE(Monedas::EsValida("USD"));
    EXPECT_FALSE(Monedas::EsValida("crc"));
    EXPECT_FALSE(Monedas::EsValida("CR"));
    EXPECT_FALSE(Monedas::EsValida(""));
    EXPECT_FALSE(Monedas::EsValida("XXX"));
    ASSERT_NE(Monedas::GetPorCodigo("CRC"), nullptr);
    EXPECT_EQ(Monedas::GetPorCodigo("CRC")->codigo, "CRC");
    EXPECT_EQ(Monedas::GetPorCodigo("ZZZ"), nullptr);
    EXPECT_EQ(Monedas::GetSimbolo("CRC"), Monedas::GetPorCodigo("CRC")->simbolo);
    EXPECT_EQ(Monedas::GetDescripcion("CRC"), Monedas::GetPorCodigo("CRC")->descripcion);
    EXPECT_TRUE(Monedas::GetSimbolo("ZZZ").empty());
    EXPECT_TRUE(Monedas::GetDescripcion("ZZZ").empty());
}

TEST(UnidadesMedidaDetalle, LaConsultaDistingueMayusculas) {
    for (const char* ok : {"Kg", "Unid", "Sp", "Spe", "St", "Os", "M", "kWh", "Al", "Alc", "Cm", "Acv", "Qq", "Cc", "Cu", "Fa"}) {
        EXPECT_TRUE(UnidadesMedida::EsValida(ok)) << ok;
    }
    for (const char* mal : {"kg", "UNID", "sp", "KWH", "m", "MM", "", "Unidad", "Otro"}) {
        EXPECT_FALSE(UnidadesMedida::EsValida(mal)) << mal;
    }
    EXPECT_EQ(UnidadesMedida::GetTodas().size(), 101u);
    EXPECT_EQ(UnidadesMedida::GetPorCodigo("zzz"), nullptr);
    EXPECT_TRUE(UnidadesMedida::GetSimbolo("zzz").empty());
    EXPECT_TRUE(UnidadesMedida::GetDescripcion("zzz").empty());
    ASSERT_NE(UnidadesMedida::GetPorCodigo("Kg"), nullptr);
    EXPECT_FALSE(UnidadesMedida::GetDescripcion("Kg").empty());
}

TEST(UnidadesMedidaDetalle, LosCodigosSonUnicos) {
    std::set<std::string> vistos;
    for (const auto& u : UnidadesMedida::GetTodas()) EXPECT_TRUE(vistos.insert(u.codigo).second) << u.codigo;
}

TEST(FormasFarmaceuticasDetalle, TieneLas229FormasConCodigosUnicos) {
    const auto& todas = FormasFarmaceuticas::GetTodas();
    EXPECT_EQ(todas.size(), 229u);
    std::set<std::string> vistos;
    for (const auto& f : todas) {
        EXPECT_FALSE(f.descripcion.empty()) << f.codigo;
        EXPECT_TRUE(vistos.insert(f.codigo).second) << f.codigo;
    }
}

TEST(FormasFarmaceuticasDetalle, LaConsultaPorCodigo) {
    EXPECT_TRUE(FormasFarmaceuticas::EsValida("01"));
    EXPECT_TRUE(FormasFarmaceuticas::EsValida("229"));
    EXPECT_FALSE(FormasFarmaceuticas::EsValida("230"));
    EXPECT_FALSE(FormasFarmaceuticas::EsValida("000"));
    EXPECT_FALSE(FormasFarmaceuticas::EsValida(""));
    EXPECT_FALSE(FormasFarmaceuticas::EsValida("abc"));
    EXPECT_EQ(FormasFarmaceuticas::GetPorCodigo("999"), nullptr);
    EXPECT_TRUE(FormasFarmaceuticas::GetDescripcion("999").empty());
    ASSERT_NE(FormasFarmaceuticas::GetPorCodigo("01"), nullptr);
    EXPECT_EQ(FormasFarmaceuticas::GetDescripcion("01"), FormasFarmaceuticas::GetPorCodigo("01")->descripcion);
}
