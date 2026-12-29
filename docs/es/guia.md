# Guía de uso

[English](../guide.md)

## Empezar

1. **Configurar listas y servidores** (el botón del engranaje): agregá cada servidor. Windows pide la contraseña y la guarda en su Administrador de credenciales. **Probar conexión** revisa los datos antes de guardar. Después marcá las bases de la lista y elegí su ambiente.
2. **Abrir…** o **Nuevo**: agregá los scripts y ordenalos con las flechas.
3. **Validar** (Ctrl+F5): corre todo dentro de una transacción y la revierte.
4. **Ejecutar** (F5): se habilita cuando la validación salió bien y nada cambió desde entonces. En una lista de Producción pide una confirmación más.

**Comprobar** revisa la conexión, la versión, el tamaño, los permisos y el último backup de cada base, sin correr scripts.

**Vista previa** muestra qué se envía a cada base. Los archivos no se unen: cada paso va por separado y por la misma conexión.

**Probar selección** valida solo el SQL marcado en el editor.

**Aplicar a** aparece cuando la lista mezcla motores, y limita un script a uno de ellos.

Con Mayús + rueda te movés hacia los costados en el SQL y en los resultados.

## Autocompletado

Mientras escribís, el editor sugiere las tablas, vistas, columnas y procedimientos de la base elegida en la lista, y las palabras de SQL. Después del alias de una tabla y un punto muestra solo las columnas de esa tabla. Con las flechas elegís, con Tab o Enter aceptás y con Esc cerrás. Ctrl+Espacio pide las sugerencias en cualquier momento.

La primera vez lee la estructura de esa base. Si no se puede conectar, sugiere solo palabras de SQL; Ctrl+Espacio vuelve a intentar y muestra el error.

## Comparar resultados

La pestaña **Diferencias** aparece cuando al menos dos bases devolvieron resultados. El resultado más repetido es la referencia, y de cada base que devolvió otra cosa se ven las filas que le faltan y las que tiene de más. El orden de las filas no importa. Esas mismas filas aparecen resaltadas en **Resultados**.

## Comparar estructuras

**Comparar estructuras**, arriba de la lista de bases, compara las bases seleccionadas con una de ellas, que elegís vos. Abarca tablas, vistas, columnas con su tipo, procedimientos, funciones y triggers. No abarca índices, claves, restricciones ni permisos. Solo se comparan bases del mismo motor, y no se cambia nada en ninguna.

## Exportar

**Exportar…** guarda los resultados. El tipo de archivo elige el formato: Excel con una hoja por script, Excel con una hoja por base, CSV o texto.

## Tiempo máximo

**Límite** fija cuánto puede tardar cada script en cada base. Si se cumple, el script se detiene y cuenta como error, así que sus cambios se revierten.

Cuando una ejecución tarda más de 10 segundos y la ventana no está al frente, Windows te avisa al terminar.

## Reintentar

Si algunas bases quedaron sin cambios, abajo aparece **Reintentar**. Selecciona solo esas, valida de nuevo y, si todo está bien, pide confirmar la ejecución.

## Si la conexión falla por el certificado

La conexión a SQL Server siempre va cifrada. Muchos servidores internos usan un certificado que Windows no puede verificar, y el error dice "La cadena de certificación fue emitida por una entidad en la que no se confía". Si el servidor es tuyo o de tu red, editalo y marcá **Confiar en el certificado aunque no se pueda verificar**. La conexión sigue cifrada, pero deja de comprobarse que el servidor sea quien dice ser. La solución de fondo es instalar en el servidor un certificado de una entidad de confianza.

## Scripts ya ejecutados

El programa recuerda qué scripts que cambian algo se confirmaron en cada base, según su contenido. La próxima vez los saltea ahí, salvo que marques **Ejecutarlo ahí de nuevo**.

## Proyectos

El menú **Proyecto** guarda y abre archivos `.bmsql` (Ctrl+S y Ctrl+O). Llevan el SQL de los scripts, su orden, las bases elegidas y las opciones. También llevan la dirección y el usuario de cada servidor, pero nunca la contraseña.

Al abrir uno:

- Si un script sigue igual en el disco, se usa el archivo. Si cambió o no está, se usa la copia del proyecto y el programa lo avisa.
- Los servidores se reconocen por su dirección. Los que faltan se agregan sin confiar en su certificado y sin contraseña.
- Si ya tenés otra lista con ese nombre, no se pisa: se crea una con "(proyecto)" al final.

## Historial

Cada ejecución queda registrada con el SQL, los mensajes y el estado de cada base. Las validaciones no. "Sin terminar" quiere decir que el programa se cortó antes del final: revisá esas bases.

## Si hay un error

- **En todas las bases**: ninguna confirma hasta que todas terminaron bien. Las transacciones quedan abiertas mientras tanto, y bloquean lo que tocaron.
- **Solo en esa base**: cada base confirma o revierte por su cuenta.

"Revisar a mano" quiere decir que no se puede asegurar cómo quedó la base.

## Idioma

La aplicación usa español si Windows está en español, e inglés en cualquier otro caso. Los mensajes que vienen del servidor o del driver ODBC salen en el idioma que ellos usen.

## Límites

- La confirmación es base por base. Si un servidor se cae justo en ese momento, unas pueden quedar confirmadas y otras no; el programa lo avisa.
- Validar ejecuta los scripts de verdad: toma bloqueos, gasta números de identidad y secuencias, y no puede deshacer lo que sale de la base (correos, `xp_cmdshell`, servidores vinculados).
- Un script con COMMIT, ROLLBACK o algo que no admite transacciones no se puede correr.
- Si un script esconde un COMMIT en SQL dinámico y además se corta la conexión, el programa no puede detectarlo.
- Cada resultado muestra hasta 500 filas. Al exportar y comparar resultados se usan esas mismas filas, y el programa avisa cuando había más.

## Dónde guarda

`%APPDATA%\BloodMultiSQL\config.json`: servidores, listas y scripts elegidos, sin contraseñas.

`%APPDATA%\BloodMultiSQL\ledger.json`: datos de cada base y scripts ya ejecutados.

`%LOCALAPPDATA%\BloodMultiSQL\runs`: el historial. Incluye el SQL y los mensajes, que pueden tener datos sensibles. Las filas de los SELECT no se guardan. No se borra solo.

## Pruebas

```powershell
.\blood.cmd test
```

Las de integración prueban el motor contra SQL Server y PostgreSQL en Docker. **Borran y vuelven a crear las bases `bm_1` a `bm_3` de esos contenedores.** Usar la imagen de SQL Server implica aceptar la licencia de Microsoft.

1. Copiá `tests/.env.example` como `tests/.env` y poné una contraseña.
2. Levantá los contenedores:

   ```powershell
   docker compose -f tests/docker-compose.yml up -d
   ```

3. Compilá la prueba:

   ```powershell
   .\blood.cmd build bmsql.integration.main -o ..\bin\integration.exe
   ```

4. Corré `sh tests/integration.sh` desde Git Bash.

`BMSQL_CONFIG` cambia la carpeta de configuración, `BMSQL_LANG` fuerza el idioma (`en` o `es`) y `BMSQL_THEME` el tema (`light` o `dark`).
