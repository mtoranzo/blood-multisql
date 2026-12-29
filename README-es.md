<p align="center"><img src="docs/images/logo.png" width="128" alt=""></p>

# Blood MultiSQL

[English](README.md)

[![Release](https://img.shields.io/github/v/release/mtoranzo/blood-multisql?label=versi%C3%B3n)](https://github.com/mtoranzo/blood-multisql/releases/latest)
[![License: MIT](https://img.shields.io/badge/licencia-MIT-blue.svg)](LICENSE)
![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
[![BLOOD 0.0.26](https://img.shields.io/badge/BLOOD-0.0.26-dc1f3a)](https://github.com/anomalyco/blood)

Aplicación de escritorio para Windows que ejecuta varios scripts SQL en muchas bases de datos a la vez. Primero valida sin aplicar cambios. Si algo falla al ejecutar, vuelve atrás en todas las bases o solo en la que falló.

Está escrita en [BLOOD](https://blood.so) 0.0.26, un lenguaje en etapa pre-alfa.

![Ventana principal](docs/images/light-es.png)

## Qué hace

- **Listas de distribución** con bases de distintos servidores y motores, y un ambiente: Producción, Prueba o Desarrollo.
- **Scripts ordenados**, con editor propio y aviso de sentencias riesgosas, como un `DELETE` sin `WHERE`.
- **Validar**: corre todo dentro de una transacción y la revierte.
- **Ejecutar**: se habilita solo después de una validación correcta. Si las filas afectadas no coinciden con las de la validación, pregunta antes de confirmar (en el modo "todas las bases").
- **Reintentar** solo en las bases que quedaron sin cambios, después de un error.
- **Resultados al instante** por base, estado por script, comparación con la validación e informe (HTML, PDF o texto). Exporta a Excel, CSV o texto.
- **Diferencias**: señala las bases que devolvieron algo distinto del resto, fila por fila.
- **Comparar estructuras**: qué tablas, columnas, procedimientos, funciones y triggers le faltan a cada base, tiene de más o tiene distintos.
- **Autocompletado** en el editor, con las tablas y columnas de la base elegida.
- **Tiempo máximo** por script, y aviso de Windows cuando termina una ejecución larga.
- **Proyectos** `.bmsql` con los scripts, las bases y las opciones, sin contraseñas.
- **Historial** de ejecuciones. No repite un script que ya se ejecutó en una base, salvo que lo pidas.
- **Inglés y español**: sigue el idioma de Windows. Español si Windows está en español, inglés en cualquier otro caso.

## Estado

| Motor | Estado |
| --- | --- |
| SQL Server | Probado con SQL Server 2022 y usuario y contraseña. Falta probar el acceso con usuario de Windows y las versiones anteriores a 2016. |
| PostgreSQL | Probado con PostgreSQL 16. |
| MySQL | Escrito, pero sin probar contra un servidor real. Solo acepta scripts que cambian datos, porque MySQL no puede volver atrás los cambios de estructura. |

Es un proyecto nuevo: probalo con bases de prueba antes de usarlo en producción, y leé los [límites](docs/es/guia.md#límites).

## Instalar

Descargá `BloodMultiSQL-Setup.exe` de la [última versión](https://github.com/mtoranzo/blood-multisql/releases/latest). Se instala para tu usuario, sin permisos de administrador, y se quita desde la Configuración de Windows. Si preferís no instalar nada, `BloodMultiSQL.exe` funciona solo.

El instalador no tiene firma digital, así que Windows puede mostrar "Windows protegió su PC". Cada versión incluye el SHA-256 de sus archivos para que puedas verificar la descarga.

También hace falta el driver ODBC de cada motor que uses: [ODBC Driver 18 for SQL Server](https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server) o [psqlODBC](https://odbc.postgresql.org/).

## Compilar

Hace falta Windows 10 u 11 de 64 bits y:

- BLOOD 0.0.26
- LLVM
- Visual Studio Build Tools 2022 con C++

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
```

El programa queda en `bin\BloodMultiSQL.exe`. `.\installer.cmd` lo compila junto con su instalador.

## Probar

```powershell
.\blood.cmd test
```

Las pruebas de integración usan Docker, con bases descartables que solo escuchan en tu PC. Están explicadas en la [guía](docs/es/guia.md#pruebas).

## Carpetas

| Carpeta | Contenido |
| --- | --- |
| `src` | Código en BLOOD, y en `src/native` lo que necesita C: cuadros de Windows, portapapeles, idioma y credenciales |
| `docs` | [Guía en inglés](docs/guide.md) e imágenes. En `docs/es` están la [guía en español](docs/es/guia.md) y el [prototipo](docs/es/prototipo/index.html) original de la interfaz |
| `installer` | Código del instalador |
| `tests` | Contenedores y script de las pruebas de integración |

## Desarrollo

En inglés: [VISION.md](VISION.md) explica para qué es la aplicación y qué no va a hacer nunca, [DESIGN.md](DESIGN.md) cómo está construida y [CLAUDE.md](CLAUDE.md) cómo se desarrolla con agentes de IA.

## Licencia

[MIT](LICENSE)
