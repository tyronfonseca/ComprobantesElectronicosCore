#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include "cec/domain/Diagnostics.h"
#include "cec/parsing/ComprobanteRequestDTO.h"

namespace cec::parsing {

/**
 * Los textos del request terminan en un XML 1.0: solo admite tabulación, salto de línea, retorno de carro y los
 * caracteres de U+0020 en adelante, sin los sustitutos ni U+FFFE y U+FFFF. Cualquier otro (un NUL, un U+0001 que llega
 * de un copiar y pegar...) produciría un XML que ningún lector acepta, así que se rechaza con la ruta del campo.
 */
namespace caracteres_xml {

/// Primer carácter que no sirve en XML 1.0 (o secuencia UTF-8 mal formada); 0 si el texto es válido. Devuelve U+FFFD
/// en la posición de un UTF-8 inválido.
inline uint32_t primerCaracterInvalido(std::string_view s) {
    size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        uint32_t cp = 0;
        size_t largo = 1;
        if (c < 0x80) {
            cp = c;
        } else if (c >= 0xC2 && c <= 0xDF) {
            largo = 2; cp = c & 0x1F;
        } else if (c >= 0xE0 && c <= 0xEF) {
            largo = 3; cp = c & 0x0F;
        } else if (c >= 0xF0 && c <= 0xF4) {
            largo = 4; cp = c & 0x07;
        } else {
            return 0xFFFD;
        }
        if (i + largo > s.size()) return 0xFFFD;
        for (size_t k = 1; k < largo; ++k) {
            const unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return 0xFFFD;
            cp = (cp << 6) | (cc & 0x3F);
        }
        // Sobrelargas, sustitutos y fuera de rango
        if ((largo == 3 && cp < 0x800) || (largo == 4 && cp < 0x10000) || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0xFFFD;
        if (cp < 0x20 && cp != 0x9 && cp != 0xA && cp != 0xD) return cp == 0 ? 0xFFFFFFFFu : cp;
        if (cp == 0xFFFE || cp == 0xFFFF) return cp;
        i += largo;
    }
    return 0;
}

inline void revisar(domain::DiagnosticList& d, const std::string& ruta, const std::string& texto) {
    const uint32_t cp = primerCaracterInvalido(texto);
    if (cp == 0) return;
    char buf[96];
    if (cp == 0xFFFFFFFFu) std::snprintf(buf, sizeof(buf), "U+0000");
    else if (cp == 0xFFFD) std::snprintf(buf, sizeof(buf), "una secuencia UTF-8 mal formada");
    else std::snprintf(buf, sizeof(buf), "U+%04X", static_cast<unsigned>(cp));
    d.addError("PARSE_CARACTER_NO_XML", ruta,
               std::string("El texto contiene un carácter que no es válido en XML 1.0 (") + buf + "); quítelo antes de enviarlo.",
               domain::DiagnosticCategory::Structural);
}

inline std::string en(const std::string& padre, const char* campo) { return padre.empty() ? campo : padre + "." + campo; }
inline std::string en(const std::string& padre, size_t i) { return padre + "[" + std::to_string(i) + "]"; }

inline void revisar(domain::DiagnosticList& d, const std::string& p, const IdentificacionInput& x) {
    revisar(d, en(p, "tipo"), x.tipo);
    revisar(d, en(p, "numero"), x.numero);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const UbicacionInput& x) {
    revisar(d, en(p, "provincia"), x.provincia);
    revisar(d, en(p, "canton"), x.canton);
    revisar(d, en(p, "distrito"), x.distrito);
    revisar(d, en(p, "barrio"), x.barrio);
    revisar(d, en(p, "otrasSenas"), x.otrasSenas);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const TelefonoInput& x) {
    revisar(d, en(p, "codigoPais"), x.codigoPais);
    revisar(d, en(p, "numTelefono"), x.numTelefono);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const DescuentoInput& x) {
    revisar(d, en(p, "montoDescuento"), x.montoDescuento);
    revisar(d, en(p, "codigoDescuento"), x.codigoDescuento);
    revisar(d, en(p, "codigoDescuentoOTRO"), x.codigoDescuentoOTRO);
    revisar(d, en(p, "naturalezaDescuento"), x.naturalezaDescuento);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const CodigoComercialInput& x) {
    revisar(d, en(p, "tipo"), x.tipo);
    revisar(d, en(p, "codigo"), x.codigo);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const ImpuestoInput& x) {
    revisar(d, en(p, "codigo"), x.codigo);
    revisar(d, en(p, "codigoImpuestoOTRO"), x.codigoImpuestoOTRO);
    revisar(d, en(p, "codigoTarifaIVA"), x.codigoTarifaIVA);
    revisar(d, en(p, "tarifa"), x.tarifa);
    revisar(d, en(p, "factorCalculoIVA"), x.factorCalculoIVA);
    revisar(d, en(p, "montoExportacion"), x.montoExportacion);
    if (x.datosImpuestoEspecifico) {
        const auto q = en(p, "datosImpuestoEspecifico");
        const auto& e = *x.datosImpuestoEspecifico;
        revisar(d, en(q, "cantidadUnidadMedida"), e.cantidadUnidadMedida);
        revisar(d, en(q, "porcentaje"), e.porcentaje);
        revisar(d, en(q, "proporcion"), e.proporcion);
        revisar(d, en(q, "volumenUnidadConsumo"), e.volumenUnidadConsumo);
        revisar(d, en(q, "impuestoUnidad"), e.impuestoUnidad);
    }
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const ExoneracionInput& x) {
    revisar(d, en(p, "tipoDocumentoEX1"), x.tipoDocumentoEX1);
    revisar(d, en(p, "tipoDocumentoOTRO"), x.tipoDocumentoOTRO);
    revisar(d, en(p, "numeroDocumento"), x.numeroDocumento);
    revisar(d, en(p, "nombreInstitucion"), x.nombreInstitucion);
    revisar(d, en(p, "nombreInstitucionOtros"), x.nombreInstitucionOtros);
    revisar(d, en(p, "fechaEmisionEX"), x.fechaEmisionEX);
    revisar(d, en(p, "tarifaExonerada"), x.tarifaExonerada);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const LineaDetalleSurtidoInput& x) {
    revisar(d, en(p, "codigoCABYS"), x.codigoCABYS);
    for (size_t i = 0; i < x.codigosComerciales.size(); ++i) revisar(d, en(en(p, "codigosComerciales"), i), x.codigosComerciales[i]);
    revisar(d, en(p, "cantidad"), x.cantidad);
    revisar(d, en(p, "unidadMedida"), x.unidadMedida);
    revisar(d, en(p, "unidadMedidaComercial"), x.unidadMedidaComercial);
    revisar(d, en(p, "detalle"), x.detalle);
    revisar(d, en(p, "precioUnitario"), x.precioUnitario);
    for (size_t i = 0; i < x.descuentos.size(); ++i) revisar(d, en(en(p, "descuentos"), i), x.descuentos[i]);
    for (size_t i = 0; i < x.impuestos.size(); ++i) revisar(d, en(en(p, "impuestos"), i), x.impuestos[i]);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const LineaDetalleInput& x) {
    revisar(d, en(p, "partidaArancelaria"), x.partidaArancelaria);
    revisar(d, en(p, "codigoCABYS"), x.codigoCABYS);
    for (size_t i = 0; i < x.codigosComerciales.size(); ++i) revisar(d, en(en(p, "codigosComerciales"), i), x.codigosComerciales[i]);
    revisar(d, en(p, "cantidad"), x.cantidad);
    revisar(d, en(p, "unidadMedida"), x.unidadMedida);
    revisar(d, en(p, "tipoTransaccion"), x.tipoTransaccion);
    revisar(d, en(p, "unidadMedidaComercial"), x.unidadMedidaComercial);
    revisar(d, en(p, "detalle"), x.detalle);
    for (size_t i = 0; i < x.numerosVINoSerie.size(); ++i) revisar(d, en(en(p, "numerosVINoSerie"), i), x.numerosVINoSerie[i]);
    revisar(d, en(p, "registroMedicamento"), x.registroMedicamento);
    revisar(d, en(p, "formaFarmaceutica"), x.formaFarmaceutica);
    for (size_t i = 0; i < x.detalleSurtido.size(); ++i) revisar(d, en(en(p, "detalleSurtido"), i), x.detalleSurtido[i]);
    revisar(d, en(p, "precioUnitario"), x.precioUnitario);
    revisar(d, en(p, "montoTotal"), x.montoTotal);
    for (size_t i = 0; i < x.descuentos.size(); ++i) revisar(d, en(en(p, "descuentos"), i), x.descuentos[i]);
    revisar(d, en(p, "subTotal"), x.subTotal);
    revisar(d, en(p, "ivaCobradoFabrica"), x.ivaCobradoFabrica);
    revisar(d, en(p, "baseImponible"), x.baseImponible);
    for (size_t i = 0; i < x.impuestos.size(); ++i) revisar(d, en(en(p, "impuestos"), i), x.impuestos[i]);
    revisar(d, en(p, "impuestoAsumidoEmisorFabrica"), x.impuestoAsumidoEmisorFabrica);
    if (x.exoneracion) revisar(d, en(p, "exoneracion"), *x.exoneracion);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const OtrosCargosInput& x) {
    revisar(d, en(p, "tipoDocumentoOC"), x.tipoDocumentoOC);
    revisar(d, en(p, "tipoDocumentoOTROS"), x.tipoDocumentoOTROS);
    if (x.identificacionTercero) revisar(d, en(p, "identificacionTercero"), *x.identificacionTercero);
    revisar(d, en(p, "nombreTercero"), x.nombreTercero);
    revisar(d, en(p, "detalle"), x.detalle);
    revisar(d, en(p, "porcentajeOC"), x.porcentajeOC);
    revisar(d, en(p, "montoCargo"), x.montoCargo);
}

inline void revisar(domain::DiagnosticList& d, const std::string& p, const InformacionReferenciaInput& x) {
    revisar(d, en(p, "tipoDocIR"), x.tipoDocIR);
    revisar(d, en(p, "tipoDocRefOTRO"), x.tipoDocRefOTRO);
    revisar(d, en(p, "numero"), x.numero);
    revisar(d, en(p, "fechaEmisionIR"), x.fechaEmisionIR);
    revisar(d, en(p, "codigo"), x.codigo);
    revisar(d, en(p, "codigoReferenciaOTRO"), x.codigoReferenciaOTRO);
    revisar(d, en(p, "razon"), x.razon);
}

} // namespace caracteres_xml

/// Agrega un error PARSE_CARACTER_NO_XML por cada texto del request con un carácter que XML 1.0 no admite.
inline void validarCaracteresXml(const ComprobanteRequestDTO& r, domain::DiagnosticList& d) {
    using namespace caracteres_xml;
    revisar(d, "tipoDocumento", r.tipoDocumento);
    revisar(d, "clave", r.clave);
    revisar(d, "proveedorSistemas", r.proveedorSistemas);
    revisar(d, "codigoActividadEmisor", r.codigoActividadEmisor);
    revisar(d, "codigoActividadReceptor", r.codigoActividadReceptor);
    revisar(d, "numeroConsecutivo", r.numeroConsecutivo);
    revisar(d, "fechaEmision", r.fechaEmision);

    revisar(d, "emisor.nombre", r.emisor.nombre);
    revisar(d, "emisor.identificacion", r.emisor.identificacion);
    revisar(d, "emisor.registroFiscal8707", r.emisor.registroFiscal8707);
    revisar(d, "emisor.nombreComercial", r.emisor.nombreComercial);
    if (r.emisor.ubicacion) revisar(d, "emisor.ubicacion", *r.emisor.ubicacion);
    revisar(d, "emisor.otrasSenasExtranjero", r.emisor.otrasSenasExtranjero);
    if (r.emisor.telefono) revisar(d, "emisor.telefono", *r.emisor.telefono);
    for (size_t i = 0; i < r.emisor.correoElectronico.size(); ++i) revisar(d, en("emisor.correoElectronico", i), r.emisor.correoElectronico[i]);

    if (r.receptor) {
        const auto& x = *r.receptor;
        revisar(d, "receptor.nombre", x.nombre);
        if (x.identificacion) revisar(d, "receptor.identificacion", *x.identificacion);
        revisar(d, "receptor.nombreComercial", x.nombreComercial);
        if (x.ubicacion) revisar(d, "receptor.ubicacion", *x.ubicacion);
        revisar(d, "receptor.otrasSenasExtranjero", x.otrasSenasExtranjero);
        if (x.telefono) revisar(d, "receptor.telefono", *x.telefono);
        revisar(d, "receptor.correoElectronico", x.correoElectronico);
    }

    revisar(d, "condicionVenta", r.condicionVenta);
    revisar(d, "condicionVentaOtros", r.condicionVentaOtros);
    for (size_t i = 0; i < r.detalleServicio.size(); ++i) revisar(d, en("detalleServicio", i), r.detalleServicio[i]);
    for (size_t i = 0; i < r.otrosCargos.size(); ++i) revisar(d, en("otrosCargos", i), r.otrosCargos[i]);
    revisar(d, "resumenFactura.codigoTipoMoneda.codigoMoneda", r.codigoMoneda);
    revisar(d, "resumenFactura.codigoTipoMoneda.tipoCambio", r.tipoCambio);
    for (size_t i = 0; i < r.mediosPago.size(); ++i) {
        const auto p = en("resumenFactura.mediosPago", i);
        revisar(d, en(p, "tipoMedioPago"), r.mediosPago[i].tipoMedioPago);
        revisar(d, en(p, "medioPagoOtros"), r.mediosPago[i].medioPagoOtros);
        revisar(d, en(p, "totalMedioPago"), r.mediosPago[i].totalMedioPago);
    }
    for (size_t i = 0; i < r.informacionReferencia.size(); ++i) revisar(d, en("informacionReferencia", i), r.informacionReferencia[i]);
}

} // namespace cec::parsing
