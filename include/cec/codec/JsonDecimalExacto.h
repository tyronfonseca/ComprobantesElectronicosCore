#pragma once
#include <json.hpp>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>

namespace cec::codec {

namespace detalle {

/// "1.5e3" -> "1500", "-2E-3" -> "-0.002". Sin cambios si no hay exponente o es desproporcionado.
inline std::string expandirExponente(const std::string& s) {
    const size_t e = s.find_first_of("eE");
    if (e == std::string::npos) return s;

    long exp = 0;
    try { exp = std::stol(s.substr(e + 1)); } catch (...) { return s; }
    if (exp > 400 || exp < -400) return s;

    std::string mant = s.substr(0, e);
    const bool negativo = !mant.empty() && mant[0] == '-';
    if (negativo) mant.erase(0, 1);
    const size_t punto = mant.find('.');
    const std::string entera = mant.substr(0, punto);
    const std::string fraccion = punto == std::string::npos ? "" : mant.substr(punto + 1);

    const std::string digitos = entera + fraccion;
    const long posicion = static_cast<long>(entera.size()) + exp; // dónde cae el punto decimal
    std::string r;
    if (posicion <= 0) r = "0." + std::string(static_cast<size_t>(-posicion), '0') + digitos;
    else if (static_cast<size_t>(posicion) >= digitos.size()) r = digitos + std::string(static_cast<size_t>(posicion) - digitos.size(), '0');
    else r = digitos.substr(0, static_cast<size_t>(posicion)) + "." + digitos.substr(static_cast<size_t>(posicion));

    // Ceros a la izquierda de la parte entera ("000150" -> "150"), dejando al menos un dígito
    const size_t primero = r.find_first_not_of('0');
    if (primero == std::string::npos) r = "0";
    else if (primero > 0 && r[primero] == '.') r.erase(0, primero - 1);
    else r.erase(0, primero);
    return negativo ? "-" + r : r;
}

/**
 * Igual que el lector DOM de nlohmann, pero un número que no cabe sin pérdida en un entero con signo de 64 bits se
 * guarda como texto con sus dígitos originales (nunca pasa por double). Así un monto JSON ("1234567890123.45679" sin
 * comillas) llega al decimal fijo del core exactamente como se escribió.
 */
template <class Json>
class SaxDecimalExacto : public nlohmann::json_sax<Json> {
    using Dom = nlohmann::detail::json_sax_dom_parser<Json>;

public:
    using number_integer_t = typename Json::number_integer_t;
    using number_unsigned_t = typename Json::number_unsigned_t;
    using number_float_t = typename Json::number_float_t;
    using string_t = typename Json::string_t;
    using binary_t = typename Json::binary_t;

    explicit SaxDecimalExacto(Json& raiz) : dom_(raiz, true) {}

    bool null() override { return dom_.null(); }
    bool boolean(bool v) override { return dom_.boolean(v); }
    bool number_integer(number_integer_t v) override { return dom_.number_integer(v); }
    bool string(string_t& v) override { return dom_.string(v); }
    bool binary(binary_t& v) override { return dom_.binary(v); }
    bool start_object(std::size_t n) override { return dom_.start_object(n); }
    bool key(string_t& v) override { return dom_.key(v); }
    bool end_object() override { return dom_.end_object(); }
    bool start_array(std::size_t n) override { return dom_.start_array(n); }
    bool end_array() override { return dom_.end_array(); }
    bool parse_error(std::size_t pos, const std::string& token, const nlohmann::detail::exception& e) override {
        return dom_.parse_error(pos, token, e);
    }

    bool number_float(number_float_t, const string_t& original) override {
        string_t texto = expandirExponente(original);
        return dom_.string(texto);
    }

    bool number_unsigned(number_unsigned_t valor) override {
        if (valor > static_cast<number_unsigned_t>(INT64_MAX)) {
            string_t texto = std::to_string(valor);
            return dom_.string(texto);
        }
        return dom_.number_unsigned(valor);
    }

private:
    Dom dom_;
};

} // namespace detalle

/// Lee un JSON conservando los números decimales como texto. Lanza std::exception si el JSON es inválido.
template <class Json = nlohmann::json>
Json parsearDecimalExacto(std::string_view texto) {
    Json raiz;
    detalle::SaxDecimalExacto<Json> sax(raiz);
    if (!Json::sax_parse(texto, &sax)) throw std::invalid_argument("JSON inválido");
    return raiz;
}

} // namespace cec::codec
