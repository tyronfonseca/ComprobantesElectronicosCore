# Pruebas

Tests de C++ con GoogleTest. Se ejecutan con:

```bash
make test                          # compila y ejecuta build/CECTests
make test FILTER='Reglas*'         # solo un grupo (filtro de GoogleTest)
./build/CECTests --gtest_list_tests
```

Con CMake: `ctest --test-dir build_cmake --output-on-failure`.

Con ThreadSanitizer:

```bash
make tsan                # compila en build_tsan/ y ejecuta el grupo Hilos*
make tsan FILTER='*'     # toda la suite con ThreadSanitizer (más lento)
```

En modo debug (el predeterminado) el Makefile activa las verificaciones de libc++ (`_LIBCPP_HARDENING_MODE_DEBUG`), que detectan comparadores inválidos, accesos fuera de rango y otros errores que en release pasarían desapercibidos.

## Organización

```
test/
├── TestMain.cpp
├── support/Fixtures.h      Requests base, motor con reloj fijo y utilidades de verificación
├── support/CertificadoPrueba.h  Certificado PKCS#12 temporal en memoria para los tests de firma
├── support/TablaReglas.h        Casos de reglas en tabla: base válida, un dato cambiado, código y ruta esperados
├── golden/                 Casos de referencia: request.json, expected.xml y expected_comprobante.json
│   └── TestGolden.cpp
└── unit/
    ├── TestReglas.cpp      Reglas del Anexo 1, una por test
    ├── TestReglasPartes.cpp, TestReglasLineas.cpp, TestReglasReferencias.cpp  Reglas en tabla (emisor y receptor, líneas, referencias) y límites del cálculo
    ├── TestMensajeReceptorReglas.cpp  Reglas del Mensaje Receptor en tabla
    ├── TestFirmaErrores.cpp  Base64, SHA-256 y rutas de error de PKCS#12 y XAdES
    ├── TestCatalogosDetalle.cpp  Totales y contenido de los catálogos y de la división territorial
    ├── TestCalculo.cpp     Montos de línea y del resumen verificados a mano
    ├── TestRecorrido.cpp   Presencia, orden y formato de los nodos del XML por tipo de comprobante
    ├── TestJsonCodec.cpp   Lectura del request JSON y errores con ruta
    ├── TestPropiedades.cpp Propiedades con datos aleatorios de semilla fija: dinero, cuadre de totales, vista previa frente a proceso, independencia del orden del JSON
    ├── TestLimites.cpp     1000 líneas, textos multibyte en el borde, JSON de 4 MB, anidación extrema y JSON truncado en cada punto
    ├── TestCApi.cpp        API de C: structs, JSON, diagnósticos, totales
    ├── TestCApiErrores.cpp API de C: punteros nulos, límites de tamaño, accesores fuera de rango, conversión de todos los structs, división territorial y catálogos
    ├── TestFirma.cpp       PKCS#12, canonicalización C14N, firma XAdES-EPES y firma en dos pasos
    ├── TestMensajeReceptor.cpp  Mensaje Receptor: lectura del comprobante recibido, reglas y XML
    ├── TestHilos.cpp       Uso concurrente de la biblioteca (ver ThreadSanitizer)
    ├── TestCatalogos.cpp   Catálogos y división territorial
    └── TestMoney.cpp       Aritmética de montos
```

## Casos de referencia (golden)

Cada carpeta de `test/golden/<caso>/` es un comprobante válido de un tipo:

| Caso | Comprobante |
|---|---|
| `fe_servicios` | Factura Electrónica de servicios |
| `fe_completa` | Factura con descuentos, exoneración, varias líneas y otros cargos |
| `fe_surtido` | Factura con surtido (componentes con distintas tarifas) |
| `fe_usd` | Factura en dólares |
| `fe_vehiculo_vin` | Factura de un vehículo con VIN |
| `te`, `nc`, `nd`, `fec`, `fee`, `rep` | Tiquete, notas de crédito y débito, compra, exportación y recibo de pago |
| `fe_exoneracion_parcial` | Exoneración de 8 puntos sobre un IVA del 13 % (el porcentaje de exoneración, 8/13, no es exacto) |
| `fe_iva_bienes_usados` | IVA del régimen de bienes usados (código 08 con factor de cálculo) |
| `fe_impuesto_combustible`, `fe_impuesto_alcohol`, `fe_impuesto_bebida` | Impuestos específicos 03, 04 y 05 junto con el IVA |
| `fe_salud_tarjeta`, `fe_iva_devuelto_mixta` | IVA devuelto: servicio de salud pagado con tarjeta y venta mixta con la tarjeta prorrateada |
| `fe_redondeo_decimales` | Cantidad con 3 decimales, precio con 5 y un descuento: redondeo half-up del monto y del impuesto |
| `fe_descuentos_multiples` | Tres descuentos en una línea (uno de regalía, que genera impuesto asumido por el emisor) |
| `rep_varias_lineas` | Recibo de pago con dos líneas |
| `nc_referencia_fee` | Nota de crédito que referencia una factura de exportación |

Estos casos cumplen dos funciones:

1. **Golden:** `TestGolden.cpp` procesa cada `request.json` y compara el XML y el comprobante en JSON con `expected.xml` y `expected_comprobante.json`, carácter por carácter.
2. **Bases válidas:** los tests de reglas parten de uno de estos requests (`fixtures::request("fe_completa")`), cambian un solo dato y verifican el diagnóstico y su ruta. Así cada test muestra exactamente qué dato provoca qué error.

Los bindings de TypeScript y Swift recorren todas las carpetas de `test/golden` (un caso nuevo queda cubierto sin tocar sus tests) y deben producir exactamente el mismo XML que el core. Los `expected.xml` también cumplen los XSD oficiales: `python3 scripts/validar_xsd.py test/golden/*/expected.xml` (lo ejecuta el CI; necesita `xmllint`).

### Regenerar los archivos esperados

Después de un cambio intencional en la salida:

```bash
GOLDEN_UPDATE=1 ./build/CECTests --gtest_filter='Golden*'
git diff test/golden    # revisar que solo cambió lo esperado
```

## Fecha de emisión

La regla de fecha de emisión rechaza fechas futuras. Para que los tests no dependan del día en que se ejecutan, `fixtures::procesar` usa un motor de reglas con un reloj fijo (2026-10-15 12:00, hora de Costa Rica).

## Datos

Todos los datos de prueba son ficticios: identificaciones inventadas, correos en el dominio reservado `example.com` y teléfonos genéricos.
