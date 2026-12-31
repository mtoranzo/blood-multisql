# Guía de uso

[English](../guide.md)

## Empezar

La aplicación tiene tres espacios, en las pestañas de arriba: **Explorar**, **Ejecutar en varias bases** y **Comparar estructuras**. Podés cambiar de espacio cuando quieras sin perder nada.

Empezá por agregar tus servidores, con **Agregar…** en Explorar. Windows pide la contraseña y la guarda en su Administrador de credenciales. **Probar conexión** revisa los datos antes de guardar. Elegí el **ambiente** de cada servidor: Producción, Prueba o Desarrollo. El **alias** es opcional, y aparece en gris al lado del nombre.

## Explorar

Elegí un servidor para ver sus bases. Hasta entonces no se lee nada. Cada base se abre en sus tablas, vistas, procedimientos, funciones y triggers. La barra detrás de un tamaño lo compara con el más grande.

- **Todas las bases de…** o **Solo las de…** una lista. Con una lista, las bases se agrupan por servidor.
- **Buscar** encuentra bases, y objetos de las bases que estén abiertas.
- **Propiedades**, a la derecha, muestra los datos de lo elegido: espacio, contenido, último backup, columnas, ubicación. El último backup se resalta cuando tiene más de 48 horas o no hay ninguno.
- Con doble clic en un objeto, con **Abrir detalle** o con el clic derecho se abre una pestaña. Una tabla tiene sus datos, columnas, índices, relaciones y definición; una base, el tamaño de cada tabla; un servidor, sus bases por tamaño y su último backup.
- El clic derecho, la tecla de menú o Mayús+F10 también llevan a **Comparar con otras bases** y a **Ejecutar en varias bases**. Esta última selecciona solo esa base en la lista que la tenga, o la agrega a la lista actual.
- Las pestañas se cierran con su ×, con el botón del medio o con Ctrl+W. F5 actualiza lo elegido: hasta entonces se conserva lo leído.

**Datos** muestra las primeras 50 filas. **Cargar todo** trae hasta 50.000 y avisa cuando había más.

**Sesiones**, en la pestaña de un servidor, muestra quién está conectado: usuario, base, estado, tiempo y sentencia. Primero van las sesiones que frenan a otras, con las que las esperan debajo, y **Bloqueo** dice a quién espera cada una o a cuántas frena. Se lee al abrirla y con **Actualizar**; no se actualiza sola. La aplicación no termina sesiones, y marca las suyas. Las sentencias solo se muestran: no se guardan en ningún lado.

Si un servidor no responde, dice **sin conexión** y seguís viendo lo último leído desde que abriste la aplicación. **Reintentar** vuelve a probar.

Para tener en cuenta:

- El explorador solo lee. Leer una tabla puede esperar a quien la esté cambiando: a los 10 segundos desiste.
- PostgreSQL y MySQL estiman las filas de una tabla, y por eso dice "unas". Tampoco registran los backups, y dice "no disponible".
- SQL Server solo muestra las conexiones activas y los backups a los usuarios con permiso para verlos.
- Para ver todas las sesiones, SQL Server necesita `VIEW SERVER STATE`, y PostgreSQL el rol `pg_read_all_stats`. Sin eso, la pestaña dice que está incompleta, y no las cuenta. En PostgreSQL, otra copia de la aplicación con el mismo usuario y desde la misma dirección también se marca como esta.
- En MySQL nunca se probó contra un servidor real.

## Consultar

**+**, al lado de las pestañas, abre una consulta en la base que estás mirando. **Nueva consulta** en el clic derecho de una tabla o una vista, o **Consulta** en su detalle, escribe un `SELECT` con sus columnas. Cada pestaña tiene su texto, su base y sus resultados. El color de la pestaña es el del ambiente de su servidor.

- **Ejecutar** (F5) ejecuta todo, o lo seleccionado. Ctrl+Enter ejecuta solo la consulta donde está el cursor.
- Los resultados van uno debajo del otro, con su tabla, sus filas y su tiempo. Si una consulta falla, los resultados anteriores quedan, las siguientes no se ejecutan, e **Ir a la línea** te lleva al error.
- Mientras se ejecuta, el mismo botón es **Detener**. No hay tiempo máximo. Podés seguir trabajando en otras pestañas.
- **100 filas**, **1.000 filas** o **Todas**, para cada resultado. "Todas" llega hasta 50.000 y lo avisa.
- Hacé clic en una celda, o en el número de una fila, y copiala con Ctrl+C. Con doble clic, o Enter, ves el valor completo.
- **Exportar a Excel…** guarda todos los resultados, una hoja por cada uno, con las filas que se muestran.
- **Mensajes** tiene lo que dice el servidor, como `PRINT` o `RAISE NOTICE`.

**Solo lectura.** Salvo que permitas cambios, nada de lo que hace una consulta queda en la base: corre dentro de una transacción que siempre vuelve atrás. Si tiene algo que escribe, como `UPDATE`, o que toca la transacción, como `COMMIT`, no se envía. **Ejecutar en varias bases…** lleva ese SQL al otro espacio como un script nuevo, con solo esa base seleccionada. En SQL Server tampoco se envía `EXEC`, ni siquiera para un procedimiento que solo lee.

### Cambiar de base con USE

Escribí `USE ` y aparecen las bases del servidor, con su tamaño. Seguí escribiendo para filtrarlas: `norte` también encuentra `sucursal_norte`. Enter, Tab o un clic escriben el nombre y pasan la pestaña a esa base, sin ejecutar nada. Las que están fuera de línea, o a las que tu usuario no puede entrar, se ven atenuadas y no se pueden elegir.

También podés ejecutar un texto que empiece con `USE`: la pestaña pasa a esa base y el resto se ejecuta ahí. Si no hay nada más, solo cambia de base.

- Funciona igual en PostgreSQL. La que cambia de base es la aplicación: el servidor nunca recibe el `USE`.
- Solo puede ir al principio, después de comentarios si querés. Si hay otro más abajo no se ejecuta nada, y dice en qué línea está. Con una selección o con Ctrl+Enter, cuenta el texto que ejecutás.
- Si el servidor no tiene esa base, no se ejecuta nada. Las propias del servidor, como `master`, no se abren.
- Cambiar de base apaga **Permitir cambios**, así que si el resto modifica datos no se ejecuta: la pestaña cambia de base y vos decidís. Si hay algo pendiente, pregunta antes.

En **Ejecutar en varias bases** no cambia nada: las bases son las de la lista.

### Plan de ejecución

**Ctrl+L**, o su botón al lado de Ejecutar, le pregunta al servidor cómo ejecutaría la consulta, **sin ejecutarla**. Como F5, toma lo seleccionado o todo. Cada sentencia tiene su plan en la pestaña **Plan de ejecución**, uno debajo del otro, y los últimos resultados quedan.

Los pasos son un árbol: cada uno toma lo que le dan los de abajo. Ves las filas que espera y su parte del costo, con el más costoso resaltado. Debajo, en palabras, lo que dice el plan: una tabla que se recorre completa, una condición que convierte tipos, o un índice que el servidor sugiere. **Copiar índice** copia su SQL; la aplicación nunca lo crea.

**Ejecutar con filas reales**, en esa pestaña, ejecuta la consulta y pone las filas reales al lado de las estimadas. Cuando están muy lejos, lo dice. Es una ejecución como cualquier otra: de solo lectura salvo que permitas cambios, con las mismas transacciones.

- Estimar un `UPDATE` o un `DELETE` no necesita **Permitir cambios**, porque no se ejecuta nada. Va por otra conexión, y no toca lo que la pestaña tenga pendiente. A los 30 segundos desiste.
- Con `USE` al principio, la pestaña pasa a esa base, igual que al ejecutar.
- Lo que cambia la estructura no tiene plan. En PostgreSQL, tampoco un procedimiento.
- SQL Server necesita el permiso `SHOWPLAN`. PostgreSQL, el permiso para ejecutar la consulta.
- Con filas reales, la consulta se lee hasta el final, aunque solo se muestren las filas del límite. En PostgreSQL recibís el plan en lugar de las filas, y no se informa cuántas filas cambiaron.
- Los porcentajes son del costo que estimó el servidor, no del tiempo.
- PostgreSQL puede calcular una función declarada como `IMMUTABLE` mientras planifica. Lo hace en una transacción de solo lectura.
- En MySQL solo está el plan estimado, y nunca se probó contra un servidor real. Las versiones viejas pueden ejecutar las subconsultas del `FROM` para estimar.
- Se muestran hasta 100 planes, con 2.000 pasos cada uno, y avisa cuando hay más.

### Modificar datos

Marcá **Permitir cambios** en la pestaña. En producción te pide que lo confirmes. Está apagado en cada pestaña nueva, cuando volvés a abrir la aplicación y cuando la pestaña cambia de base.

- **Transacciones automáticas**: cada ejecución es una transacción. Si todo sale bien se confirma; si algo falla o la detenés, vuelve todo atrás. Un `UPDATE` o `DELETE` sin `WHERE`, un `TRUNCATE` o un `DROP` no se confirma solo: ves cuántas filas tocó y decidís.
- **Transacciones manuales**: lo que ejecutás queda pendiente hasta que elijas **Confirmar** o **Volver atrás**. Podés ejecutar más en la misma transacción, como un `SELECT` para revisar lo que cambiaste.

Lo pendiente vuelve atrás solo a los 5 minutos. Cada ejecución empieza la cuenta de nuevo. Mientras tanto la pestaña tiene un **•**, los otros espacios lo muestran abajo, y otras personas pueden quedar esperando esos datos. Cerrar la pestaña o la aplicación, o cambiar su base o sus opciones, pregunta antes.

Si una ejecución falla con algo pendiente, solo vuelve atrás esa ejecución. Cuando el servidor no lo permite, el aviso dice si solo podés volver atrás, o que ya volvió todo atrás.

**Revisá a mano**, en rojo, quiere decir que no se puede saber qué quedó en la base: un procedimiento terminó la transacción por su cuenta, o se perdió la conexión al confirmar. Mirá los datos antes de volver a ejecutar.

Lo que no se envía, ni siquiera con cambios permitidos:

- `BEGIN`, `COMMIT`, `ROLLBACK` y similares: la transacción la maneja la aplicación.
- Lo que no puede ir en una transacción, como `CREATE DATABASE`, `VACUUM` o `CREATE INDEX CONCURRENTLY`.
- Un `USE` que no esté [al principio](#cambiar-de-base-con-use).
- En SQL Server, lo que actúa fuera de la base, como `xp_cmdshell` u `OPENQUERY`.
- En MySQL, los cambios de estructura: MySQL los confirma al instante.

Lo que no está garantizado:

- Volver atrás no devuelve los números de identidad ni de secuencias, ni deshace lo que un procedimiento hizo fuera de la base, como enviar un correo.
- Solo se mira el texto que ejecutás. Un `WHERE` que siempre se cumple, o un `DELETE` sin `WHERE` dentro de un procedimiento, no te espera.
- Cuando SQL Server no permite distinguirlas, las filas afectadas incluyen las de triggers y procedimientos, y el aviso lo dice. Con `SET NOCOUNT ON` el servidor no informa cuántas.
- En SQL Server, un procedimiento que vuelve atrás por su cuenta también termina en "revisá a mano", porque lo que vino después pudo quedar confirmado.
- PostgreSQL tiene que ser versión 10 o posterior. En MySQL nada de esto se probó contra un servidor real.

**Generar** `SELECT`, `INSERT`, `UPDATE`, `DELETE` o `CREATE`, en el clic derecho de una tabla, lo escribe en una pestaña nueva con sus columnas reales. Completá lo que está entre `<` y `>`.

**Archivos.** **Abrir .sql…** muestra los últimos 20 archivos que abriste o guardaste, acá o en **Ejecutar en varias bases**. Elegí uno con un clic, o con las flechas y Enter; marcá varios para abrirlos juntos; o buscá por nombre o carpeta. **Examinar…** abre el cuadro de Windows, que se abre directamente si la lista está vacía. Un archivo que se movió o se eliminó, o cuya unidad no responde, se ve atenuado, y su × lo quita de la lista.

Cada archivo se abre en la última base en la que se usó, o en la que estás mirando si ese servidor ya no está. Abrir no ejecuta nada. Si ya está abierto, va a su pestaña.

Los archivos se guardan con la codificación y los fines de línea que tenían. Un `*` al lado del nombre quiere decir que hay cambios sin guardar. Si otro programa cambió el archivo, pregunta antes de reemplazarlo. Cuando volvés a abrir la aplicación, las pestañas siguen ahí con su texto, sin resultados.

| Atajo | Qué hace |
| --- | --- |
| F5 | Ejecutar todo, o lo seleccionado |
| Ctrl+Enter | Ejecutar la consulta del cursor |
| Ctrl+L | Ver el plan de ejecución estimado, sin ejecutar |
| Ctrl+O | Abrir archivos .sql |
| Ctrl+S | Guardar |
| Ctrl+W | Cerrar la pestaña |
| Flechas, Re Pág y Av Pág | Moverte por las celdas, después de elegir una |
| Ctrl+C | Copiar la celda o la fila |
| Enter | Ver el valor completo |

**Historial**, en el panel de la derecha, tiene las consultas que ejecutaste, con su hora, su base y su resultado, y si lo que cambiaron se confirmó. Buscá por texto o por base. Con un clic se abre una en una pestaña nueva con su base, sin ejecutarla. Guarda las últimas 500, hasta 2 MB en total, y ninguna de más de 500 KB. El SQL puede tener datos sensibles: si desmarcás **Guardar consultas**, las nuevas no se guardan, y **Borrar…** las elimina todas. Las ejecuciones en varias bases tienen [su propio historial](#historial).

**Fragmentos**, en el mismo panel, son partes de SQL con un nombre. Con un clic se escribe uno donde está el cursor. Con el clic derecho, o con **…**, lo abrís en una pestaña nueva, le cambiás el nombre o lo eliminás. **Guardar consulta como fragmento…** toma lo seleccionado, o toda la pestaña. Hay algunos para empezar: tablas por tamaño, sesiones abiertas, una columna por su nombre y valores repetidos. En una consulta ves los de su motor y los tuyos.

Para tener en cuenta:

- Una consulta igual toma bloqueos mientras corre, y gasta números de secuencias. Una función que actúa fuera de la transacción, como `dblink` o `pg_terminate_backend`, no se puede deshacer.
- En SQL Server, un lote con variables siempre se envía entero, también con Ctrl+Enter.
- Cada ejecución guarda hasta 100 resultados y 400 MB. Un valor se corta al millón de letras, y a las 32.000 en Excel.
- En MySQL nunca se probó contra un servidor real.

## Ejecutar en varias bases

1. **Configurar listas y servidores** (el botón del engranaje): marcá las bases de la lista. Una lista toma el ambiente más delicado de sus servidores: con uno en Producción, toda la lista es de Producción.
2. **Abrir…**, con los mismos [archivos recientes](#consultar), o **Nuevo**: agregá los scripts y ordenalos con las flechas.
3. **Validar** (Ctrl+F5): corre todo dentro de una transacción y vuelve todo atrás.
4. **Ejecutar** (F5): se habilita cuando la validación salió bien y nada cambió desde entonces. En una lista de Producción pide una confirmación más.

**Comprobar** revisa la conexión, la versión, el tamaño, los permisos y el último backup de cada base, sin correr scripts.

**Vista previa** muestra qué se envía a cada base. Los archivos no se unen: cada paso va por separado y por la misma conexión.

**Probar selección** valida solo el SQL marcado en el editor.

**Aplicar a** aparece cuando la lista mezcla motores, y limita un script a uno de ellos.

Con Mayús + rueda te movés hacia los costados en el SQL y en los resultados.

## Autocompletado

Funciona en las consultas y en **Ejecutar en varias bases**, con la base elegida en la lista.

- Después de `JOIN`: primero las uniones completas por clave foránea con las tablas que ya escribiste, con alias y condición, como `customers c ON c.id = o.customer_id`. Después, las demás tablas. Después de `ON`, las condiciones por clave foránea.
- Después de `FROM`, `UPDATE` o `INTO`: tablas y vistas. En `FROM` y `JOIN`, con un alias que no estés usando.
- Después de un alias y un punto: sus columnas, con su tipo, si son parte de la clave y a qué tabla apuntan. También las de una subconsulta o un `WITH`, cuando se pueden deducir.
- En el resto: columnas de las tablas de esa sentencia, funciones y palabras de SQL.
- Con el cursor justo después del `*` de un `SELECT`: reemplazarlo por sus columnas.

No hace falta escribir el principio: `cid` encuentra `customer_id`. Lo que más elegís va primero, hasta que cerrás la aplicación.

Con las flechas elegís, con Tab o Enter aceptás y con Esc cerrás. Si lo que escribiste puede estar completo, como un alias, Enter baja de línea hasta que elijas con las flechas. Ctrl+Espacio pide las sugerencias en cualquier momento.

Los nombres de cada base se leen una sola vez, cuando empezás a escribir en ella, y se conservan los de las últimas 6 bases. Si cambió su estructura, usá **Actualizar** en el clic derecho de la base. Si no se puede conectar, hay solo palabras de SQL; Ctrl+Espacio vuelve a intentar y muestra el error.

## Comparar resultados

La pestaña **Diferencias** aparece cuando al menos dos bases devolvieron resultados. El resultado más repetido es la referencia, y de cada base que devolvió otra cosa se ven las filas que le faltan y las que tiene de más. El orden de las filas no importa. Esas mismas filas aparecen resaltadas en **Resultados**.

## Comparar estructuras

En el espacio **Comparar estructuras**, elegí la **referencia** y la base que querés comparar con ella, entre las de todos tus servidores. Para comparar varias con la misma referencia, seleccionalas en la lista de distribución y elegí **Comparar estructuras** arriba de ella. No se cambia nada en ninguna. **Comparar con** también dice cuántos objetos difieren en cada una, o por qué no se pudo comparar. Solo se comparan bases del mismo motor.

La lista muestra los objetos distintos, los que faltan y los que están solo en esa base. Elegí uno para ver su SQL de los dos lados, con las líneas que difieren marcadas: `≠` cambió, `−` está solo en la referencia, `+` está solo en la comparada. Las flechas, o F8 y Mayús+F8, van de una diferencia a la otra; arriba y abajo recorren la lista.

Una tabla es un solo objeto: sus columnas, claves, restricciones e índices son líneas de su SQL. Lo mismo pasa con los índices de una vista.

**Ignorar** deja de lado, al comparar, lo que no suele importar. El SQL se muestra siempre completo.

- **Espacios en blanco**: espacios y saltos de línea fuera de los textos y de los nombres entre comillas.
- **Comentarios**: los de vistas, procedimientos, funciones y triggers.
- **Nombres automáticos**: los que el motor les pone a las restricciones y los índices cuando nadie elige uno. PostgreSQL no dice cuáles son: un nombre cuenta como automático si es exactamente el que pondría PostgreSQL.

**Copiar todo** y **Exportar…** dan las diferencias de todas las bases como texto. La comparación queda ahí hasta que elijas **Limpiar** o empieces otra.

Lo que no hace:

- No compara permisos, el orden de las columnas, si una restricción o un trigger está deshabilitado, ni opciones de almacenamiento como la compresión, las particiones o el factor de relleno. Tampoco compara secuencias, tipos ni sinónimos.
- Un objeto cifrado, o que no tenés permiso para ver, aparece como **sin comparar**. Nunca se cuenta como igual.
- Si dos definiciones son demasiado distintas, solo empareja cómo empiezan y cómo terminan, y lo avisa.
- En MySQL nunca se probó contra un servidor real. Antes de la versión 8.0.16 no se comparan las restricciones CHECK.

## Exportar

**Exportar…** guarda los resultados. El tipo de archivo elige el formato: Excel con una hoja por script, Excel con una hoja por base, CSV o texto.

## Tiempo máximo

**Límite** fija cuánto puede tardar cada script en cada base. Si se cumple, el script se detiene y cuenta como error, así que sus cambios vuelven atrás.

Cuando una ejecución tarda más de 10 segundos y la ventana no está al frente, Windows te avisa al terminar.

## Reintentar

Si algunas bases quedaron sin cambios, abajo aparece **Reintentar**. Selecciona solo esas, valida de nuevo y, si todo está bien, pide confirmar la ejecución.

## Si la conexión falla por el certificado

La conexión a SQL Server siempre va cifrada. Muchos servidores internos usan un certificado que Windows no puede verificar, y el error dice "La cadena de certificación fue emitida por una entidad en la que no se confía". Si el servidor es tuyo o de tu red, editalo y marcá **Confiar en el certificado aunque no se pueda verificar**. La conexión sigue cifrada, pero deja de comprobarse que el servidor sea quien dice ser. La solución de fondo es instalar en el servidor un certificado de una entidad de confianza.

## Scripts ya ejecutados

El programa recuerda qué scripts que cambian algo se confirmaron en cada base, según su contenido. La próxima vez los saltea ahí, salvo que marques **Ejecutarlo ahí de nuevo**.

## Proyectos

El menú **Proyecto**, en **Ejecutar en varias bases**, guarda y abre archivos `.bmsql` (Ctrl+S y Ctrl+O). Llevan el SQL de los scripts, su orden, las bases elegidas y las opciones. También llevan la dirección y el usuario de cada servidor, pero nunca la contraseña.

Al abrir uno:

- Si un script sigue igual en el disco, se usa el archivo. Si cambió o no está, se usa la copia del proyecto y el programa lo avisa.
- Los servidores se reconocen por su dirección. Los que faltan se agregan sin confiar en su certificado y sin contraseña.
- Un servidor que ya tenés conserva su ambiente, salvo que el del proyecto sea más delicado.
- Si ya tenés otra lista con ese nombre, no se pisa: se crea una con "(proyecto)" al final.

## Historial

Cada ejecución queda registrada con el SQL, los mensajes y el estado de cada base. Las validaciones no. "Sin terminar" quiere decir que el programa se cortó antes del final: revisá esas bases.

## Si hay un error

- **En todas las bases**: ninguna confirma hasta que todas terminaron bien. Las transacciones quedan abiertas mientras tanto, y bloquean lo que tocaron.
- **Solo en esa base**: cada base confirma o vuelve atrás por su cuenta.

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

`%APPDATA%\BloodMultiSQL\config.json`: servidores, listas, scripts elegidos, dónde están los archivos recientes y el texto de las consultas abiertas, sin contraseñas ni resultados.

`%APPDATA%\BloodMultiSQL\ledger.json`: datos de cada base y scripts ya ejecutados.

`%APPDATA%\BloodMultiSQL\queries.json`: el historial de las consultas, con su SQL, que puede tener datos sensibles. No tiene las filas que devolvieron.

`%APPDATA%\BloodMultiSQL\snippets.json`: los fragmentos.

`%LOCALAPPDATA%\BloodMultiSQL\runs`: el historial de las ejecuciones en varias bases. Incluye el SQL y los mensajes, que pueden tener datos sensibles. Las filas de los SELECT no se guardan. No se borra solo.

## Rendimiento

Mediana, con el mínimo y el máximo entre paréntesis. Medido el 30/12/2026 con la versión 0.5.0 en desarrollo:

- **PC**: AMD Ryzen 7 7445HS (6 núcleos, 12 hilos), 64 GB de memoria, disco NVMe, Windows 11 Pro 10.0.26300. El procesador estaba al 5 o 6 % antes de empezar.
- **Servidores**: SQL Server 2022 (16.0.4335.5) y PostgreSQL 16.16, en contenedores en la misma PC. No hay demora de red: con servidores reales, todo lo que consulta una base tarda más.
- **Drivers**: ODBC Driver 18 for SQL Server (2018.187.1.1) y PostgreSQL Unicode (18.0.0.9).

| Abrir | Milisegundos |
| --- | ---: |
| Primera vez de una copia nueva del programa, 10 veces | 288 (286 a 318) |
| Veces siguientes, 20 veces | 220 (204 a 253) |

Se cuenta desde que arranca el proceso hasta que la ventana se puede ver y responde. La primera vez después de encender la PC no se midió, y probablemente tarda más. La ventana estaba en un escritorio de Windows que no se muestra en la pantalla, y eso puede cambiar un poco este tiempo.

| Ejecuciones y consultas, en milisegundos | SQL Server | PostgreSQL |
| --- | ---: | ---: |
| Validar, 1 base | 59 (51 a 63) | 61 (59 a 84) |
| Validar, 30 bases, una por una | 1.238 (1.193 a 2.485) | 1.386 (1.332 a 1.438) |
| Validar, 30 bases, de a 6 | 331 (318 a 339) | 433 (412 a 463) |
| Ejecutar, 1 base | 59 (54 a 71) | 63 (57 a 100) |
| Ejecutar, 30 bases, una por una | 1.120 (1.074 a 1.152) | 1.679 (1.612 a 1.761) |
| Ejecutar, 30 bases, de a 6 | 465 (455 a 496) | 523 (501 a 543) |
| Primeras 100 filas, con la conexión | 25 (23 a 30) | 35 (32 a 57) |
| Primeras 100 filas, ya conectada | 7 (6 a 8) | 9 (8 a 10) |
| 50.000 filas | 169 (151 a 185) | 418 (397 a 425) |

10 vueltas, después de una que no se cuenta. Cada vuelta va en el orden contrario a la anterior, salvo que la validación siempre va antes que su ejecución. El script tiene 4 sentencias: `UPDATE`, `INSERT`, `DELETE` y `SELECT`, sobre tablas de 10.000 filas. Son tiempos del mismo código que usa la aplicación, sin dibujar la ventana. Validar una por una en SQL Server tardó el doble una vez, en la misma vuelta de las dos mediciones: puede ser una tarea del servidor que llega después de cierta cantidad de trabajo, pero no se confirmó.

| Memoria, en MB | Privada | En la memoria física |
| --- | ---: | ---: |
| Recién abierta | 156 (156 a 157) | 124 (124 a 124) |
| Con un servidor y una base abiertos en Explorar | 163 (162 a 164) | 130 (130 a 130) |
| Pico al validar en 30 bases, de a 6 | 188 (185 a 189) | 138 (137 a 140) |
| Después de 1 validación | 184 (183 a 184) | 134 (134 a 134) |
| Después de 5 validaciones | 186 (185 a 187) | 136 (135 a 136) |
| Pico al ejecutar en 30 bases, de a 6 | 191 (190 a 192) | 142 (141 a 142) |
| Con 50.000 filas en pantalla, primera vez | 205 (204 a 206) | 155 (155 a 155) |
| Después de cerrarlas | 189 (186 a 192) | 140 (140 a 140) |
| Con 50.000 filas en pantalla, quinta vez | 207 (202 a 208) | 166 (162 a 166) |
| Después de cerrarlas, y 30 segundos más tarde | 193 (188 a 194) | 151 (147 a 152) |

5 sesiones. "Privada" es la que usa solo la aplicación, y es la del README. "En la memoria física" cuenta también la que comparte con otros programas, como las bibliotecas de Windows, y deja afuera lo que Windows pasó al disco.

Para tener en cuenta:

- Cerrar un resultado grande no devuelve toda su memoria. En otra prueba, ejecutar 120 veces una consulta de 50.000 filas en la misma pestaña pasó de 213 MB, después de 10 veces, a 255 MB. Con 100 filas no crece. Cerrar la aplicación libera todo.
- Los programas que leen la ventana, como un lector de pantalla, hacen crecer su memoria: leerla entera 90 veces sumó 25 MB.
- La medición completa se repitió desde el principio, y las medianas de los tiempos y de la memoria cambiaron hasta un 7 %.

Para repetirla, con los contenedores y la contraseña de las [pruebas](#pruebas):

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
.\blood.cmd build bmsql.measure.main -o ..\bin\measure.exe
powershell -ExecutionPolicy Bypass -File tests\measure.ps1
```

Tarda unos 12 minutos, y abre y cierra la ventana muchas veces. Crea las bases `measure_01` a `measure_30` en los contenedores y dos contraseñas en el Administrador de credenciales (`BloodMultiSQL/9001` y `9002`), y las borra al final. **Si esas bases ya existen, las elimina.** Los resultados quedan en `bin\measure`.

## Pruebas

```powershell
.\blood.cmd test
```

Las de integración prueban la ejecución, la comparación, el explorador, las consultas, los planes, las sesiones y las sugerencias contra SQL Server y PostgreSQL en Docker. **Borran y vuelven a crear las bases `bm_1` a `bm_3` de esos contenedores, y los usuarios `bm_reader` y `bm_poor`.** Usar la imagen de SQL Server implica aceptar la licencia de Microsoft.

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
