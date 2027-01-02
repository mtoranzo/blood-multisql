<p align="center"><img src="docs/images/logo.png" width="128" alt=""></p>

# Blood MultiSQL

[English](README.md)

[![Release](https://img.shields.io/github/v/release/mtoranzo/blood-multisql?label=versi%C3%B3n)](https://github.com/mtoranzo/blood-multisql/releases/latest)
[![License: MIT](https://img.shields.io/badge/licencia-MIT-blue.svg)](LICENSE)
![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
[![BLOOD 0.0.28](https://img.shields.io/badge/BLOOD-0.0.28-dc1f3a)](https://github.com/anomalyco/blood)

Aplicación de escritorio para Windows que explora bases de datos, ejecuta varios scripts SQL en muchas a la vez y compara sus estructuras. Primero valida sin aplicar cambios. Si algo falla al ejecutar, vuelve atrás en todas las bases o solo en la que falló.

Está escrita en [BLOOD](https://blood.so) 0.0.28, un lenguaje en etapa pre-alfa.

![Explorar: servidores, bases, una consulta y sus resultados](docs/images/light-es.png)

<details><summary>Más capturas: ejecutar en varias bases, comparar estructuras y el tema oscuro</summary>

![Ejecutar en varias bases: scripts, bases y los resultados de cada una](docs/images/run-es.png)

![Comparar estructuras: los objetos distintos y su SQL lado a lado](docs/images/compare-es.png)

![Explorar, tema oscuro](docs/images/dark-es.png)

</details>

## Qué hace

- **Explorar** servidores, bases, tablas, vistas y código: tamaños, último backup, columnas, índices, relaciones, definición y filas. Solo lee. **Sesiones** muestra quién está conectado y quién bloquea a quién.
- **Consultar** cualquier base en pestañas, con los resultados de cada `SELECT` uno debajo del otro. Es de solo lectura hasta que permitas cambios en esa pestaña. Al escribir `USE` ofrece las bases del servidor y pasa la pestaña a la que elijas. Abre y guarda archivos `.sql`, con los últimos 20 a mano, escribe el `SELECT`, `INSERT`, `UPDATE`, `DELETE` o `CREATE` de una tabla, y exporta a Excel.
- **Plan de ejecución**: cómo ejecutaría el servidor una consulta, sin ejecutarla, o con las filas reales después de ejecutarla. Señala el paso más costoso y los índices que sugiere el servidor.
- **Cambiar datos** desde una consulta, con transacciones: automáticas, que se confirman solo si todo sale bien, o manuales, pendientes hasta que confirmes o vuelvas atrás. Lo que no tiene `WHERE` siempre te espera.
- **Listas de distribución** con bases de distintos servidores y motores. Cada servidor tiene un ambiente: Producción, Prueba o Desarrollo.
- **Scripts ordenados**, con editor propio y aviso de sentencias riesgosas, como un `DELETE` sin `WHERE`.
- **Validar**: corre todo dentro de una transacción y vuelve todo atrás.
- **Ejecutar**: se habilita solo después de una validación correcta. Si las filas afectadas no coinciden con las de la validación, pregunta antes de confirmar (en el modo "todas las bases").
- **Reintentar** solo en las bases que quedaron sin cambios, después de un error.
- **Resultados al instante** por base, estado por script, comparación con la validación e informe (HTML, PDF o texto). Exporta a Excel, CSV o texto.
- **Diferencias**: señala las bases que devolvieron algo distinto del resto, fila por fila.
- **Comparar estructuras** de dos bases cualesquiera, o de varias con una: qué tablas, vistas, procedimientos, funciones y triggers le faltan a cada base, tiene de más o tiene distintos, con el SQL de las dos lado a lado. En Oracle, también paquetes, tipos, secuencias y sinónimos.
- **Autocompletado** en los dos editores: tablas, columnas y uniones completas por clave foránea, con su alias y su condición. No le pregunta nada al servidor mientras escribís.
- **Historial y fragmentos**: cada consulta que ejecutaste, con su base y su resultado, y partes de SQL para volver a usar.
- **Tiempo máximo** por script, y aviso de Windows cuando termina una ejecución larga.
- **Proyectos** `.bmsql` con los scripts, las bases y las opciones, sin contraseñas.
- **Historial** de ejecuciones. No repite un script que ya se ejecutó en una base, salvo que lo pidas.
- **Instalar los controladores** de SQL Server, PostgreSQL y Oracle, si faltan: los descarga del sitio de su fabricante, solo cuando lo pedís, y comprueba que sean los publicados.
- **La misma configuración en varias PC**, con las contraseñas de los servidores cifradas con una contraseña maestra que solo vos sabés.
- **Inglés y español**: sigue el idioma de Windows. Español si Windows está en español, inglés en cualquier otro caso.

## Estado

| Motor | Estado |
| --- | --- |
| SQL Server | Probado con SQL Server 2022 y usuario y contraseña. Falta probar el acceso con usuario de Windows y las versiones anteriores a 2016. |
| PostgreSQL | Probado con PostgreSQL 16. |
| MySQL | Escrito, pero sin probar contra un servidor real. Solo acepta scripts que cambian datos, porque MySQL no puede volver atrás los cambios de estructura. |
| Oracle | Probado con Oracle Database 26ai Free y usuario y contraseña. Cada esquema cuenta como una base. Solo acepta scripts que cambian datos, porque Oracle no puede volver atrás los cambios de estructura. Falta probar las versiones anteriores a 26ai, los clústeres y otras formas de conectarse. La guía tiene [lo que necesita](docs/es/guia.md#conectarse-a-oracle). |

La instalación de un controlador está probada hasta la descarga y sus comprobaciones. Falta probar el último paso, con el permiso de administrador de Windows en una PC sin controladores.

Es un proyecto nuevo: probalo con bases de prueba antes de usarlo en producción, y leé los [límites](docs/es/guia.md#límites).

## Rendimiento

| Qué | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| Ejecutar un script de 4 sentencias en 1 base | 0,07 s | 0,07 s | 0,33 s |
| En 30 bases, una por una | 1,17 s | 1,50 s | sin medir |
| En 30 bases, de a 6 | 0,47 s | 0,55 s | sin medir |
| Consultar 50.000 filas | 0,26 s | 0,59 s | 1,38 s |
| Leer y comparar dos bases de 3.000 objetos | 1,30 s | 1,97 s | 4,65 s |

Se abre en 0,30 s y es un solo archivo de 5,5 MB. Usa 163 MB de memoria recién abierta, 195 MB en el pico de ejecutar en 30 bases de SQL Server y 209 MB con 50.000 filas en pantalla. Después de cerrarlas quedan 194 MB. Comparar esas dos bases llega a 233 MB en SQL Server y a 315 MB en Oracle.

Son medianas medidas el 1/1/2027 con la versión 0.6.0 y un AMD Ryzen 7 7445HS, 64 GB y un disco NVMe, en Windows 11. Las bases tenían pocos datos y estaban en contenedores en la misma PC, así que no hay demora de red: con servidores reales tarda más. La [guía](docs/es/guia.md#rendimiento) tiene todos los números y cómo repetirlos.

## Instalar

Descargá `BloodMultiSQL-Setup.exe` de la [última versión](https://github.com/mtoranzo/blood-multisql/releases/latest). Se instala para tu usuario, sin permisos de administrador, y se quita desde la Configuración de Windows. Si preferís no instalar nada, `BloodMultiSQL.exe` funciona solo.

Todo se guarda en una carpeta al lado de la aplicación, `BloodMultiSQL-Data`. Tené las dos en OneDrive o Google Drive para usarlas desde varias PC, y antes leé [cómo hacerlo](docs/es/guia.md#usarlo-en-varias-pc): vale lo que guarde la última PC, y ese servicio recibe las direcciones, los usuarios y el SQL de los historiales. Todavía falta probarlo con esos servicios.

El instalador no tiene firma digital, así que Windows puede mostrar "Windows protegió su PC". Cada versión incluye el SHA-256 de sus archivos para que puedas verificar la descarga.

Cada motor necesita su controlador ODBC. Si en la PC falta el de SQL Server, PostgreSQL u Oracle, la aplicación ofrece descargarlo de su fabricante e instalarlo, con permiso de administrador. También podés instalarlo vos: [ODBC Driver 18 for SQL Server](https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server) o [psqlODBC](https://github.com/postgresql-interfaces/psqlodbc/releases). La [guía](docs/es/guia.md#controladores) lo explica.

## Compilar

Hace falta Windows 10 u 11 de 64 bits y:

- BLOOD 0.0.28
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
| `docs` | [Guía en inglés](docs/guide.md) e imágenes. En `docs/es` están la [guía en español](docs/es/guia.md) y los prototipos de la interfaz: [explorar](docs/es/prototipo/explorador.html) y [ejecutar](docs/es/prototipo/index.html) |
| `installer` | Código del instalador |
| `tests` | Contenedores y script de las pruebas de integración, y el script que mide el rendimiento |

## Desarrollo

En inglés: [VISION.md](VISION.md) explica para qué es la aplicación y qué no va a hacer nunca, [DESIGN.md](DESIGN.md) cómo está construida y [CLAUDE.md](CLAUDE.md) cómo se desarrolla con agentes de IA.

## Licencia

[MIT](LICENSE)
