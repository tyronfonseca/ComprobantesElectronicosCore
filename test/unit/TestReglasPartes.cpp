#include "../support/TablaReglas.h"

/*
 * Reglas del Anexo 1 sobre el encabezado, el emisor, el receptor, la ubicación, las identificaciones, los otros
 * cargos y los medios de pago. Cada caso cambia un solo dato de un comprobante válido (ver support/TablaReglas.h).
 */

using namespace cec::parsing;
using fixtures::CasoRegla;

namespace {

ReceptorInput receptorMinimo() {
    ReceptorInput r;
    r.nombre = "CLIENTE DE PRUEBA";
    r.identificacion = IdentificacionInput{"02", "3101000202"};
    return r;
}

OtrosCargosInput cargo(const std::string& tipo, const std::string& detalle, const std::string& monto) {
    OtrosCargosInput c;
    c.tipoDocumentoOC = tipo;
    c.detalle = detalle;
    c.montoCargo = monto;
    return c;
}

// ── Encabezado: actividad, clave, consecutivo, fecha, condición de venta, medios de pago ─────────

std::vector<CasoRegla> casosEncabezado() {
    return {
        {"actividad del emisor obligatoria en FE", "fe_servicios", [](auto& r) { r.codigoActividadEmisor.clear(); }, "RULE_ACTIVIDAD_EMISOR_REQUIRED", "codigoActividadEmisor"},
        {"actividad del emisor obligatoria en FEE", "fee", [](auto& r) { r.codigoActividadEmisor.clear(); }, "RULE_ACTIVIDAD_EMISOR_REQUIRED"},
        {"actividad del emisor de 5 caracteres", "fe_servicios", [](auto& r) { r.codigoActividadEmisor = "62010"; }, "RULE_ACTIVIDAD_FORMAT", "codigoActividadEmisor"},
        {"actividad del emisor de 7 caracteres", "fe_servicios", [](auto& r) { r.codigoActividadEmisor = "6201011"; }, "RULE_ACTIVIDAD_FORMAT"},
        {"actividad del receptor de 5 caracteres", "fe_servicios", [](auto& r) { r.codigoActividadReceptor = "68100"; }, "RULE_ACTIVIDAD_RECEPTOR_FORMAT", "codigoActividadReceptor"},
        {"actividad del emisor prohibida en REP", "rep", [](auto& r) { r.codigoActividadEmisor = "620101"; }, "RULE_REP_ACTIVIDAD_PROHIBIDA", "codigoActividadEmisor"},
        {"actividad del receptor prohibida en REP", "rep", [](auto& r) { r.codigoActividadReceptor = "620101"; }, "RULE_ACTIVIDAD_RECEPTOR_PROHIBIDA"},
        {"nombre comercial del emisor prohibido en REP", "rep", [](auto& r) { r.emisor.nombreComercial = "Mi Marca"; }, "RULE_REP_NOMBRE_COMERCIAL_PROHIBIDO", "emisor.nombreComercial"},

        {"clave con una letra fuera de la identificación", "fe_servicios", [](auto& r) { r.clave[3] = 'A'; }, "RULE_CLAVE_FORMAT", "clave"},
        {"clave con un guion", "fe_servicios", [](auto& r) { r.clave[30] = '-'; }, "RULE_CLAVE_FORMAT"},
        {"clave con un espacio", "fe_servicios", [](auto& r) { r.clave[49] = ' '; }, "RULE_CLAVE_FORMAT"},
        {"clave con otro código de país", "fe_servicios", [](auto& r) { r.clave.replace(0, 3, "507"); }, "RULE_CLAVE_CODIGO_PAIS"},
        {"situación 0 en la clave", "fe_servicios", [](auto& r) { r.clave[41] = '0'; }, "RULE_CLAVE_SITUACION"},
        {"situación 4 en la clave", "fe_servicios", [](auto& r) { r.clave[41] = '4'; }, "RULE_CLAVE_SITUACION"},
        {"consecutivo distinto al de la clave", "fe_servicios", [](auto& r) { r.numeroConsecutivo.back() = '9'; }, "RULE_CLAVE_CONSECUTIVO_MISMATCH"},
        {"tipo de documento de la clave distinto", "fe_servicios", [](auto& r) { r.clave.replace(29, 2, "04"); }, "RULE_CLAVE_TIPO_DOC"},
        {"tipo de documento de la clave de un REP", "rep", [](auto& r) { r.clave.replace(29, 2, "01"); }, "RULE_REP_CLAVE_TIPO_DOC"},
        {"identificación de la clave distinta a la del emisor", "fe_servicios", [](auto& r) { r.clave.replace(9, 12, "000000000999"); }, "RULE_CLAVE_IDENTIFICACION_MISMATCH"},
        {"identificación de la clave de una FEC con la del emisor", "fec", [](auto& r) { r.clave.replace(9, 12, "000100000909"); }, "RULE_CLAVE_IDENTIFICACION_MISMATCH"},

        {"consecutivo de 19 dígitos", "fe_servicios", [](auto& r) { r.numeroConsecutivo.pop_back(); }, "RULE_CONSECUTIVO_LENGTH", "numeroConsecutivo"},
        {"consecutivo de 21 dígitos", "fe_servicios", [](auto& r) { r.numeroConsecutivo += "1"; }, "RULE_CONSECUTIVO_LENGTH"},
        {"consecutivo con una letra", "fe_servicios", [](auto& r) { r.numeroConsecutivo[12] = 'X'; }, "RULE_CONSECUTIVO_LENGTH"},
        {"consecutivo vacío", "fe_servicios", [](auto& r) { r.numeroConsecutivo.clear(); }, "RULE_CONSECUTIVO_LENGTH"},
        {"consecutivo de otro tipo en un REP", "rep", [](auto& r) { r.numeroConsecutivo.replace(8, 2, "01"); }, "RULE_REP_CONSECUTIVO_TIPO_DOC"},

        {"fecha con mes 13", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-13-01T10:00:00-06:00"; }, "RULE_FECHA_EMISION_FORMAT", "fechaEmision"},
        {"fecha 30 de febrero", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-02-30T10:00:00-06:00"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha 29 de febrero de un año no bisiesto", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-02-29T10:00:00-06:00"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha sin zona horaria", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-09-01T13:48:02"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha con hora 24", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-09-01T24:00:00-06:00"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha con zona horaria inválida", "fe_servicios", [](auto& r) { r.fechaEmision = "2026-09-01T13:48:02+25:00"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha en otro formato", "fe_servicios", [](auto& r) { r.fechaEmision = "01/09/2026"; }, "RULE_FECHA_EMISION_FORMAT"},
        {"fecha vacía", "fe_servicios", [](auto& r) { r.fechaEmision.clear(); }, "RULE_FECHA_EMISION_FORMAT"},

        {"plazo de crédito en un REP", "rep", [](auto& r) { r.plazoCredito = 30; }, "RULE_REP_PLAZO_CREDITO_PROHIBIDO", "plazoCredito"},
        {"condición 09 fuera del REP", "fe_servicios", [](auto& r) { r.condicionVenta = "09"; }, "RULE_CONDICION_VENTA_EXCLUSIVA_REP", "condicionVenta"},
        {"condición 11 fuera del REP", "fe_servicios", [](auto& r) { r.condicionVenta = "11"; }, "RULE_CONDICION_VENTA_EXCLUSIVA_REP"},
        {"condición 01 en un REP", "rep", [](auto& r) { r.condicionVenta = "01"; }, "RULE_REP_CONDICION_VENTA_INVALID"},
        {"plazo de crédito en cero", "fe_servicios", [](auto& r) { r.condicionVenta = "02"; r.plazoCredito = 0; }, "RULE_PLAZO_CREDITO_FORMAT", "plazoCredito"},
        {"plazo de crédito de 6 dígitos", "fe_servicios", [](auto& r) { r.condicionVenta = "02"; r.plazoCredito = 100000; }, "RULE_PLAZO_CREDITO_FORMAT"},
        {"plazo de crédito negativo", "fe_servicios", [](auto& r) { r.condicionVenta = "02"; r.plazoCredito = -5; }, "RULE_PLAZO_CREDITO_FORMAT"},
        {"venta a crédito en IVA sin plazo", "fe_servicios", [](auto& r) { r.condicionVenta = "10"; r.plazoCredito.reset(); }, "RULE_PLAZO_CREDITO_REQUIRED"},
        {"condición fuera de la nota 5", "fe_servicios", [](auto& r) { r.condicionVenta = "55"; }, "RULE_CONDICION_VENTA_INVALID"},
        {"condición otros con detalle de 4 caracteres", "fe_servicios", [](auto& r) { r.condicionVenta = "99"; r.condicionVentaOtros = "abcd"; }, "RULE_CONDICION_VENTA_OTROS_REQUIRED"},
        {"condición otros con detalle de 101 caracteres", "fe_servicios", [](auto& r) { r.condicionVenta = "99"; r.condicionVentaOtros = std::string(101, 'a'); }, "RULE_CONDICION_VENTA_OTROS_REQUIRED"},

        {"FE sin medios de pago", "fe_servicios", [](auto& r) { r.mediosPago.clear(); }, "RULE_MEDIO_PAGO_REQUIRED", "resumenFactura.mediosPago"},
        {"TE sin medios de pago", "te", [](auto& r) { r.mediosPago.clear(); }, "RULE_MEDIO_PAGO_REQUIRED"},
        {"cinco medios de pago", "fe_servicios", [](auto& r) { r.mediosPago.assign(5, MedioPagoInput{"01", "", "10"}); }, "RULE_MEDIO_PAGO_MAX_EXCEEDED"},
        {"dos medios y uno sin monto", "fe_servicios", [](auto& r) { r.mediosPago = {{"01", "", "50000"}, {"04", "", ""}}; }, "RULE_MEDIO_PAGO_MONTO_NON_POSITIVE", "resumenFactura.mediosPago[1].totalMedioPago"},
        {"medio de pago con monto negativo", "fe_servicios", [](auto& r) { r.mediosPago = {{"04", "", "-1"}}; }, "RULE_MEDIO_PAGO_MONTO_NON_POSITIVE"},
        {"medio de pago fuera de la nota 6", "fe_servicios", [](auto& r) { r.mediosPago = {{"55", "", ""}}; }, "RULE_MEDIO_PAGO_TIPO_INVALID", "resumenFactura.mediosPago[0].tipoMedioPago"},
        {"medio de pago otros sin detalle", "fe_servicios", [](auto& r) { r.mediosPago = {{"99", "ab", ""}}; }, "RULE_MEDIO_PAGO_OTROS_LENGTH"},
    };
}

CEC_TABLA_REGLAS(ReglasEncabezadoTabla, casosEncabezado);

// ── Emisor ───────────────────────────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosEmisor() {
    return {
        {"proveedor de sistemas con guion", "fe_servicios", [](auto& r) { r.proveedorSistemas = "3101-225890"; }, "RULE_PROVEEDOR_SISTEMAS_FORMAT", "proveedorSistemas"},
        {"proveedor de sistemas de 21 caracteres", "fe_servicios", [](auto& r) { r.proveedorSistemas = std::string(21, '1'); }, "RULE_PROVEEDOR_SISTEMAS_FORMAT"},
        {"nombre del emisor de 4 caracteres", "fe_servicios", [](auto& r) { r.emisor.nombre = "abcd"; }, "RULE_EMISOR_NOMBRE_LENGTH", "emisor.nombre"},
        {"nombre del emisor de 101 caracteres", "fe_servicios", [](auto& r) { r.emisor.nombre = std::string(101, 'a'); }, "RULE_EMISOR_NOMBRE_LENGTH"},
        {"emisor no contribuyente sin condición 13", "fec", [](auto& r) { r.emisor.identificacion = {"06", "ABC123"}; }, "RULE_EMISOR_NO_CONTRIBUYENTE_CONDICION_13", "emisor.identificacion.tipo"},
        {"emisor no contribuyente fuera de FEC", "fe_servicios", [](auto& r) { r.emisor.identificacion = {"06", "ABC123"}; }, "RULE_EMISOR_NO_CONTRIBUYENTE_CONDICION_13"},
        {"nombre comercial del emisor de 2 caracteres", "fe_servicios", [](auto& r) { r.emisor.nombreComercial = "ab"; }, "RULE_EMISOR_NOMBRE_COMERCIAL_LENGTH", "emisor.nombreComercial"},
        {"nombre comercial del emisor de 81 caracteres", "fe_servicios", [](auto& r) { r.emisor.nombreComercial = std::string(81, 'a'); }, "RULE_EMISOR_NOMBRE_COMERCIAL_LENGTH"},
        {"ubicación del emisor prohibida en REP", "rep", [](auto& r) { r.emisor.ubicacion = UbicacionInput{"1", "01", "01", "", "Calle 1, casa 2"}; }, "RULE_REP_EMISOR_UBICACION_PROHIBIDA", "emisor.ubicacion"},
        {"teléfono del emisor prohibido en REP", "rep", [](auto& r) { r.emisor.telefono = TelefonoInput{"506", "22223333"}; }, "RULE_REP_EMISOR_TELEFONO_PROHIBIDO", "emisor.telefono"},
        {"ubicación del emisor obligatoria en FE", "fe_servicios", [](auto& r) { r.emisor.ubicacion.reset(); }, "RULE_UBICACION_REQUERIDO", "emisor.ubicacion"},
        {"ubicación del emisor obligatoria en TE", "te", [](auto& r) { r.emisor.ubicacion.reset(); }, "RULE_UBICACION_REQUERIDO"},
        {"ubicación del emisor obligatoria en FEC con persona física", "fec", [](auto& r) { r.emisor.ubicacion.reset(); }, "RULE_UBICACION_REQUERIDO"},
        {"FE sin correo del emisor", "fe_servicios", [](auto& r) { r.emisor.correoElectronico.clear(); }, "RULE_EMISOR_EMAIL_MIN", "emisor.correoElectronico"},
        {"REP sin correo del emisor", "rep", [](auto& r) { r.emisor.correoElectronico.clear(); }, "RULE_EMISOR_EMAIL_MIN"},
        {"cinco correos del emisor", "fe_servicios", [](auto& r) { r.emisor.correoElectronico.assign(5, "a@example.com"); }, "RULE_EMISOR_EMAIL_MAX"},
        {"otras señas extranjero del emisor fuera de FEC", "fe_servicios", [](auto& r) { r.emisor.otrasSenasExtranjero = "100 Main Street"; }, "RULE_EMISOR_OTRAS_SENAS_EXTRANJERO_PROHIBIDO", "emisor.otrasSenasExtranjero"},
        {"otras señas extranjero del emisor en FEC con cédula", "fec", [](auto& r) { r.emisor.otrasSenasExtranjero = "100 Main Street"; }, "RULE_EMISOR_OTRAS_SENAS_EXTRANJERO_PROHIBIDO"},
        {"otras señas extranjero del emisor demasiado cortas", "fec", [](auto& r) { r.emisor.identificacion = {"05", "US123456"}; r.emisor.otrasSenasExtranjero = "abc"; }, "RULE_EMISOR_OTRAS_SENAS_EXTRANJERO_LENGTH"},
        {"otras señas extranjero del emisor demasiado largas", "fec", [](auto& r) { r.emisor.identificacion = {"05", "US123456"}; r.emisor.otrasSenasExtranjero = std::string(301, 'a'); }, "RULE_EMISOR_OTRAS_SENAS_EXTRANJERO_LENGTH"},
    };
}

CEC_TABLA_REGLAS(ReglasEmisorTabla, casosEmisor);

// ── Receptor ─────────────────────────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosReceptor() {
    return {
        {"FEC sin receptor", "fec", [](auto& r) { r.receptor.reset(); }, "RULE_FEC_RECEPTOR_REQUIRED", "receptor"},
        {"REP sin receptor", "rep", [](auto& r) { r.receptor.reset(); }, "RULE_REP_RECEPTOR_REQUIRED", "receptor"},
        {"FE sin receptor", "fe_servicios", [](auto& r) { r.receptor.reset(); }, "RULE_FE_RECEPTOR_REQUIRED", "receptor"},
        {"FEC sin identificación del receptor", "fec", [](auto& r) { r.receptor->identificacion.reset(); }, "RULE_RECEPTOR_ID_REQUIRED", "receptor.identificacion"},
        {"REP sin identificación del receptor", "rep", [](auto& r) { r.receptor->identificacion.reset(); }, "RULE_REP_RECEPTOR_ID_REQUIRED", "receptor.identificacion"},
        {"FE sin identificación del receptor", "fe_servicios", [](auto& r) { r.receptor->identificacion.reset(); }, "RULE_RECEPTOR_ID_REQUIRED"},
        {"nombre del receptor de 2 caracteres", "fe_servicios", [](auto& r) { r.receptor->nombre = "ab"; }, "RULE_RECEPTOR_NOMBRE_LENGTH", "receptor.nombre"},
        {"nombre del receptor de 101 caracteres", "fe_servicios", [](auto& r) { r.receptor->nombre = std::string(101, 'a'); }, "RULE_RECEPTOR_NOMBRE_LENGTH"},
        {"teléfono del receptor prohibido en REP", "rep", [](auto& r) { r.receptor->telefono = TelefonoInput{"506", "22223333"}; }, "RULE_REP_RECEPTOR_TELEFONO_PROHIBIDO", "receptor.telefono"},
        {"nombre comercial del receptor prohibido en REP", "rep", [](auto& r) { r.receptor->nombreComercial = "Mi Marca"; }, "RULE_REP_RECEPTOR_NOMBRE_COMERCIAL_PROHIBIDO", "receptor.nombreComercial"},
        {"ubicación del receptor prohibida en REP", "rep", [](auto& r) { r.receptor->ubicacion = UbicacionInput{"1", "01", "01", "", "Calle 1, casa 2"}; }, "RULE_REP_RECEPTOR_UBICACION_PROHIBIDA", "receptor.ubicacion"},
        {"otras señas extranjero prohibidas en REP", "rep", [](auto& r) { r.receptor->otrasSenasExtranjero = "100 Main Street"; }, "RULE_REP_RECEPTOR_OTRAS_SENAS_EXTRANJERO_PROHIBIDO"},
        {"nombre comercial del receptor de 2 caracteres", "fe_servicios", [](auto& r) { r.receptor->nombreComercial = "ab"; }, "RULE_RECEPTOR_NOMBRE_COMERCIAL_LENGTH", "receptor.nombreComercial"},
        {"ubicación en un receptor extranjero no domiciliado", "fee", [](auto& r) { r.receptor->ubicacion = UbicacionInput{"1", "01", "01", "", "Calle 1, casa 2"}; }, "RULE_RECEPTOR_EXTRANJERO_UBICACION_PROHIBIDA", "receptor.ubicacion"},
        {"ubicación del receptor en FEE", "fee", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"02", "3101000202"}; r.receptor->ubicacion = UbicacionInput{"1", "01", "01", "", "Calle 1, casa 2"}; }, "RULE_FEE_RECEPTOR_UBICACION_PROHIBIDA"},
        {"otras señas extranjero del receptor en FEC", "fec", [](auto& r) { r.receptor->otrasSenasExtranjero = "100 Main Street"; }, "RULE_FEC_RECEPTOR_OTRAS_SENAS_EXTRANJERO_PROHIBIDO", "receptor.otrasSenasExtranjero"},
        {"otras señas extranjero con receptor nacional en FE", "fe_servicios", [](auto& r) { r.receptor->otrasSenasExtranjero = "100 Main Street"; }, "RULE_FE_RECEPTOR_OTRAS_SENAS_EXTRANJERO_TIPO_ID"},
        {"otras señas extranjero del receptor de 3 caracteres", "te", [](auto& r) { auto rec = receptorMinimo(); rec.otrasSenasExtranjero = "abc"; r.receptor = rec; }, "RULE_RECEPTOR_OTRAS_SENAS_EXTRANJERO_LENGTH"},
        {"otras señas extranjero del receptor de 301 caracteres", "fee", [](auto& r) { r.receptor->otrasSenasExtranjero = std::string(301, 'a'); }, "RULE_RECEPTOR_OTRAS_SENAS_EXTRANJERO_LENGTH"},
        {"receptor no contribuyente", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"06", "ABC123"}; }, "RULE_RECEPTOR_NO_CONTRIBUYENTE_PROHIBIDO", "receptor.identificacion.tipo"},
        {"correo del receptor inválido", "fe_servicios", [](auto& r) { r.receptor->correoElectronico = "no-es-un-correo"; }, "RULE_EMAIL_FORMAT", "receptor.correoElectronico"},
    };
}

CEC_TABLA_REGLAS(ReglasReceptorTabla, casosReceptor);

// ── Ubicación, correo, teléfono e identificaciones (ayudantes compartidos) ───────────────────────

std::vector<CasoRegla> casosAyudantes() {
    return {
        {"cantón de un dígito", "fe_servicios", [](auto& r) { r.emisor.ubicacion->canton = "8"; }, "RULE_UBICACION_CANTON_FORMAT", "emisor.ubicacion.canton"},
        {"cantón con letras", "fe_servicios", [](auto& r) { r.emisor.ubicacion->canton = "0A"; }, "RULE_UBICACION_CANTON_FORMAT"},
        {"distrito de un dígito", "fe_servicios", [](auto& r) { r.emisor.ubicacion->distrito = "1"; }, "RULE_UBICACION_DISTRITO_FORMAT", "emisor.ubicacion.distrito"},
        {"distrito con letras", "fe_servicios", [](auto& r) { r.emisor.ubicacion->distrito = "x1"; }, "RULE_UBICACION_DISTRITO_FORMAT"},
        {"distrito inexistente en el cantón", "fe_servicios", [](auto& r) { r.emisor.ubicacion->distrito = "99"; }, "RULE_UBICACION_DISTRITO_INVALID", "emisor.ubicacion.distrito"},
        {"provincia 0", "fe_servicios", [](auto& r) { r.receptor->ubicacion->provincia = "0"; }, "RULE_UBICACION_PROVINCIA_FORMAT", "receptor.ubicacion.provincia"},
        {"provincia de dos dígitos", "fe_servicios", [](auto& r) { r.receptor->ubicacion->provincia = "10"; }, "RULE_UBICACION_PROVINCIA_FORMAT"},
        {"barrio de 4 caracteres", "fe_servicios", [](auto& r) { r.emisor.ubicacion->barrio = "abcd"; }, "RULE_UBICACION_BARRIO_LENGTH", "emisor.ubicacion.barrio"},
        {"barrio de 51 caracteres", "fe_servicios", [](auto& r) { r.emisor.ubicacion->barrio = std::string(51, 'a'); }, "RULE_UBICACION_BARRIO_LENGTH"},
        {"otras señas de 4 caracteres", "fe_servicios", [](auto& r) { r.emisor.ubicacion->otrasSenas = "abcd"; }, "RULE_UBICACION_OTRAS_SENAS_LENGTH", "emisor.ubicacion.otrasSenas"},
        {"otras señas del emisor de 251 caracteres", "fe_servicios", [](auto& r) { r.emisor.ubicacion->otrasSenas = std::string(251, 'a'); }, "RULE_UBICACION_OTRAS_SENAS_LENGTH"},
        {"otras señas del receptor de 161 caracteres", "fe_servicios", [](auto& r) { r.receptor->ubicacion->otrasSenas = std::string(161, 'a'); }, "RULE_UBICACION_OTRAS_SENAS_LENGTH", "receptor.ubicacion.otrasSenas"},

        {"correo vacío", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {""}; }, "RULE_EMAIL_EMPTY", "emisor.correoElectronico[0]"},
        {"correo de más de 160 caracteres", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {std::string(150, 'a') + "@example.com"}; }, "RULE_EMAIL_LENGTH"},
        {"correo sin arroba", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {"facturacion.example.com"}; }, "RULE_EMAIL_FORMAT", "emisor.correoElectronico[0]"},
        {"correo sin dominio", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {"facturacion@"}; }, "RULE_EMAIL_FORMAT"},
        {"correo con espacio", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {"fact uracion@example.com"}; }, "RULE_EMAIL_FORMAT"},
        {"segundo correo inválido", "fe_servicios", [](auto& r) { r.emisor.correoElectronico = {"a@example.com", "malo"}; }, "RULE_EMAIL_FORMAT", "emisor.correoElectronico[1]"},

        {"código de país de 4 dígitos", "fe_servicios", [](auto& r) { r.emisor.telefono->codigoPais = "5060"; }, "RULE_TELEFONO_CODIGO_PAIS_FORMAT", "emisor.telefono.codigoPais"},
        {"código de país con letras", "fe_servicios", [](auto& r) { r.emisor.telefono->codigoPais = "CR"; }, "RULE_TELEFONO_CODIGO_PAIS_FORMAT"},
        {"código de país vacío", "fe_servicios", [](auto& r) { r.receptor->telefono->codigoPais.clear(); }, "RULE_TELEFONO_CODIGO_PAIS_FORMAT", "receptor.telefono.codigoPais"},
        {"teléfono con guion", "fe_servicios", [](auto& r) { r.emisor.telefono->numTelefono = "2200-0101"; }, "RULE_TELEFONO_NUMERO_FORMAT"},
        {"teléfono de 21 dígitos", "fe_servicios", [](auto& r) { r.emisor.telefono->numTelefono = std::string(21, '2'); }, "RULE_TELEFONO_NUMERO_FORMAT"},
        {"teléfono vacío", "fe_servicios", [](auto& r) { r.emisor.telefono->numTelefono.clear(); }, "RULE_TELEFONO_NUMERO_FORMAT"},
        {"teléfono corto es advertencia", "fe_servicios", [](auto& r) { r.emisor.telefono->numTelefono = "1234567"; }, "RULE_TELEFONO_NUMERO_ESPECIAL", "emisor.telefono.numTelefono", true},

        {"cédula física con letra", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"01", "10234A678"}; }, "RULE_ID_NON_NUMERIC", "receptor.identificacion.numero"},
        {"cédula física que empieza con cero", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"01", "023405678"}; }, "RULE_CEDULA_FISICA_ZERO"},
        {"cédula jurídica con guion", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"02", "3-101-0002"}; }, "RULE_ID_NON_ALPHANUMERIC"},
        {"cédula jurídica con una ñ", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"02", "31010\xC3\xB1" "202"}; }, "RULE_ID_NON_ALPHANUMERIC"},
        {"DIMEX de 10 dígitos", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"03", "1234567890"}; }, "RULE_DIMEX_LENGTH"},
        {"DIMEX de 13 dígitos", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"03", "1558000000011"}; }, "RULE_DIMEX_LENGTH"},
        {"DIMEX que empieza con cero", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"03", "055800000001"}; }, "RULE_DIMEX_ZERO"},
        {"DIMEX con letras", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"03", "15580000000A"}; }, "RULE_ID_NON_NUMERIC"},
        {"NITE de 9 dígitos", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"04", "123456789"}; }, "RULE_NITE_LENGTH"},
        {"NITE con letras", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"04", "12345678AB"}; }, "RULE_ID_NON_NUMERIC"},
        {"extranjero de 21 caracteres", "fee", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"05", std::string(21, 'A')}; }, "RULE_ID_EXTRANJERO_LENGTH"},
        {"extranjero vacío", "fee", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"05", ""}; }, "RULE_ID_EXTRANJERO_LENGTH"},
        {"extranjero con guion", "fee", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"05", "US-123"}; }, "RULE_ID_NON_ALPHANUMERIC"},
        {"tipo de identificación fuera de la nota 4", "fe_servicios", [](auto& r) { r.receptor->identificacion = IdentificacionInput{"07", "123456789"}; }, "RULE_ID_TIPO_INVALID"},
    };
}

CEC_TABLA_REGLAS(ReglasAyudantesTabla, casosAyudantes);

// ── Otros cargos ─────────────────────────────────────────────────────────────────────────────────

std::vector<CasoRegla> casosOtrosCargos() {
    return {
        {"dieciséis otros cargos", "fe_completa", [](auto& r) { r.otrosCargos.assign(16, cargo("06", "Servicio 10% de ley", "100")); }, "RULE_OTROS_CARGOS_MAX_EXCEEDED", "otrosCargos"},
        {"otros cargos en un REP", "rep", [](auto& r) { r.otrosCargos.push_back(cargo("06", "Servicio", "100")); }, "RULE_REP_OTROS_CARGOS_PROHIBIDO"},
        {"tipo de cargo fuera de la nota 16", "fe_completa", [](auto& r) { r.otrosCargos[0].tipoDocumentoOC = "55"; }, "RULE_CARGO_TIPO_INVALID", "otrosCargos[0].tipoDocumentoOC"},
        {"detalle del cargo vacío", "fe_completa", [](auto& r) { r.otrosCargos[0].detalle.clear(); }, "RULE_CARGO_DETALLE_LENGTH", "otrosCargos[0].detalle"},
        {"detalle del cargo de 161 caracteres", "fe_completa", [](auto& r) { r.otrosCargos[0].detalle = std::string(161, 'a'); }, "RULE_CARGO_DETALLE_LENGTH"},
        {"monto del cargo en cero", "fe_completa", [](auto& r) { r.otrosCargos[0].montoCargo = "0"; }, "RULE_CARGO_MONTO_NON_POSITIVE", "otrosCargos[0].montoCargo"},
        {"monto del cargo negativo", "fe_completa", [](auto& r) { r.otrosCargos[1].montoCargo = "-5"; }, "RULE_CARGO_MONTO_NON_POSITIVE", "otrosCargos[1].montoCargo"},
        {"nombre del tercero prohibido en FEE", "fee", [](auto& r) { auto c = cargo("01", "Contribución parafiscal", "100"); c.nombreTercero = "Tercero Ejemplo"; r.otrosCargos.push_back(c); }, "RULE_FEE_CARGO_NOMBRE_TERCERO_PROHIBIDO"},
        {"tipo de cargo 99 sin descripción", "fe_completa", [](auto& r) { r.otrosCargos[0].tipoDocumentoOC = "99"; }, "RULE_CARGO_TIPO_OTROS_LENGTH", "otrosCargos[0].tipoDocumentoOTROS"},
        {"tipo de cargo 99 con descripción de 4 caracteres", "fe_completa", [](auto& r) { r.otrosCargos[0].tipoDocumentoOC = "99"; r.otrosCargos[0].tipoDocumentoOTROS = "abcd"; }, "RULE_CARGO_TIPO_OTROS_LENGTH"},
        {"porcentaje del cargo negativo", "fe_completa", [](auto& r) { r.otrosCargos[0].porcentajeOC = "-5"; }, "RULE_CARGO_PORCENTAJE_NEGATIVO", "otrosCargos[0].porcentajeOC"},
        {"tercero no contribuyente", "fe_completa", [](auto& r) { r.otrosCargos[1].identificacionTercero = IdentificacionInput{"06", "ABC123"}; }, "RULE_CARGO_TERCERO_NO_CONTRIBUYENTE", "otrosCargos[1].identificacionTercero.tipo"},
        {"cédula del tercero con formato inválido", "fe_completa", [](auto& r) { r.otrosCargos[1].identificacionTercero = IdentificacionInput{"02", "31010"}; }, "RULE_CEDULA_JURIDICA_LENGTH", "otrosCargos[1].identificacionTercero.numero"},
        {"cobro de un tercero sin nombre", "fe_completa", [](auto& r) { r.otrosCargos[1].nombreTercero.clear(); }, "RULE_CARGO_TERCERO_REQUIRED"},
        {"cobro de un tercero sin identificación", "fe_completa", [](auto& r) { r.otrosCargos[1].identificacionTercero.reset(); }, "RULE_CARGO_TERCERO_REQUIRED"},
        {"nombre del tercero de 4 caracteres", "fe_completa", [](auto& r) { r.otrosCargos[1].nombreTercero = "abcd"; }, "RULE_CARGO_NOMBRE_TERCERO_LENGTH", "otrosCargos[1].nombreTercero"},
    };
}

CEC_TABLA_REGLAS(ReglasOtrosCargosTabla, casosOtrosCargos);

} // namespace

// ── Casos que no caben en una tabla ──────────────────────────────────────────────────────────────

TEST(ReglasMensajes, LasPosicionesSeCuentanDesdeUnoComoEnElAnexo) {
    struct Caso { const char* codigo; const char* fragmento; std::function<void(ComprobanteRequestDTO&)> muta; };
    const Caso casos[] = {
        {"RULE_CLAVE_SITUACION", "posición 42", [](auto& r) { r.clave[41] = '0'; }},
        {"RULE_CLAVE_TIPO_DOC", "posiciones 30-31", [](auto& r) { r.clave.replace(29, 2, "04"); }},
    };
    for (const auto& c : casos) {
        auto req = fixtures::request("fe_servicios");
        c.muta(req);
        const auto res = fixtures::procesar(req);
        bool visto = false;
        for (const auto& d : res.diagnostics.items()) {
            if (d.code == c.codigo) {
                visto = true;
                EXPECT_NE(d.message.find(c.fragmento), std::string::npos) << d.message;
            }
        }
        EXPECT_TRUE(visto) << c.codigo << "\n" << fixtures::diagnosticos(res);
    }
}

TEST(ReglasPartesValidas, UnaIdentificacionJuridicaAlfanumericaEsValida) {
    auto req = fixtures::request("fe_servicios");
    req.receptor->identificacion = IdentificacionInput{"02", "3101A00202"}; // el Registro Nacional admite letras
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_ID_NON_ALPHANUMERIC"));
}

TEST(ReglasPartesValidas, ElCorreoConCaracteresEspecialesPermitidosEsValido) {
    auto req = fixtures::request("fe_servicios");
    req.emisor.correoElectronico = {"juan.perez+facturas@sub.example.com", "\"con espacio\"@example.com"};
    const auto res = fixtures::procesar(req);
    EXPECT_FALSE(fixtures::tiene(res, "RULE_EMAIL_FORMAT")) << fixtures::diagnosticos(res);
}

TEST(ReglasPartesValidas, UnCorreoDeExactamente160CaracteresEsValido) {
    auto req = fixtures::request("fe_servicios");
    req.emisor.correoElectronico = {std::string(160 - std::string("@example.com").size(), 'a') + "@example.com"};
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_EMAIL_LENGTH"));
}

TEST(ReglasPartesValidas, LosLargosSeCuentanEnCaracteresNoEnBytes) {
    auto req = fixtures::request("fe_servicios");
    req.emisor.nombre = "ÑÑÑÑÑ";                                // 5 caracteres, 10 bytes
    req.receptor->nombre = "ÁÉÍ";                               // 3 caracteres, 6 bytes
    req.emisor.nombreComercial = std::string(80, 'a');
    req.emisor.ubicacion->otrasSenas = "ñandú";                  // 5 caracteres
    const auto res = fixtures::procesar(req);
    EXPECT_FALSE(fixtures::tiene(res, "RULE_EMISOR_NOMBRE_LENGTH"));
    EXPECT_FALSE(fixtures::tiene(res, "RULE_RECEPTOR_NOMBRE_LENGTH"));
    EXPECT_FALSE(fixtures::tiene(res, "RULE_UBICACION_OTRAS_SENAS_LENGTH"));
    req.emisor.nombre = "ÑÑÑÑ";                                  // 4 caracteres aunque tenga 8 bytes
    EXPECT_TRUE(fixtures::tiene(fixtures::procesar(req), "RULE_EMISOR_NOMBRE_LENGTH"));
}

TEST(ReglasPartesValidas, ElPlazoDeCreditoValidoNoDaError) {
    auto req = fixtures::request("fe_servicios");
    req.condicionVenta = "02";
    req.plazoCredito = 99999;
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_PLAZO_CREDITO_FORMAT"));
    req.plazoCredito = 1;
    EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_PLAZO_CREDITO_FORMAT"));
}

TEST(ReglasPartesValidas, LasFechasConZonaZYFraccionesDeSegundoSeAceptan) {
    auto req = fixtures::request("te");
    for (const char* f : {"2026-10-01T17:00:00Z", "2026-10-01T11:00:00.123-06:00", "2026-10-01T11:00:00.123456+00:00", "2024-02-29T10:00:00-06:00"}) {
        req.fechaEmision = f;
        EXPECT_FALSE(fixtures::tiene(fixtures::procesar(req), "RULE_FECHA_EMISION_FORMAT")) << f;
    }
}
