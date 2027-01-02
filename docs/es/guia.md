# Guía de uso

[English](../guide.md)

## Empezar

La aplicación tiene tres espacios, en las pestañas de arriba: **Explorar**, **Ejecutar en varias bases** y **Comparar estructuras**. Podés cambiar de espacio cuando quieras sin perder nada.

Empezá por agregar tus servidores, con **Agregar…** en Explorar. Windows pide la contraseña y la guarda en su Administrador de credenciales, o [cifrada con tu contraseña maestra](#contraseña-maestra). **Probar conexión** revisa los datos antes de guardar. Elegí el **ambiente** de cada servidor: Producción, Prueba o Desarrollo. El **alias** es opcional, y aparece en gris al lado del nombre.

### Conectarse a Oracle

Un servidor Oracle necesita su dirección, su puerto (1521 si lo dejás vacío), su **nombre del servicio**, como `ORCLPDB1`, y un usuario con contraseña. En Oracle, **cada esquema cuenta como una base**: la aplicación se conecta con tu usuario y después pasa al esquema, así que un nombre sin esquema se busca ahí.

La conexión tiene que estar cifrada. Si el servidor no lo permite, la conexión falla, salvo que marques **Permitir conexión sin cifrar**.

Tu usuario necesita `CREATE SESSION`, y permiso para lo que hagan tus scripts y consultas. El resto es opcional, y la aplicación avisa cuando falta. El rol `SELECT_CATALOG_ROLE` incluye todos estos permisos. No da acceso a las tablas, pero sí muestra el SQL que ejecutan otros usuarios, que puede tener datos:

| Para | Necesita leer | Sin eso |
| --- | --- | --- |
| Ver el tamaño de otros esquemas | `DBA_SEGMENTS` | Solo el tamaño del tuyo |
| Ver el último backup | `V$BACKUP_DATAFILE` | "No disponible" |
| Ver las sesiones, y cancelar un cambio que espera más de 30 segundos a otra sesión | `GV$SESSION` | No hay sesiones, y el cambio sigue esperando hasta que lo detengas |
| Saber que un procedimiento confirmó algo aparte | `V$MYSTAT` | Dice que no puede saberlo |
| Plan de ejecución con las filas reales | `V$SESSION` y `V$SQL_PLAN_STATISTICS_ALL` | La consulta no se ejecuta. El plan estimado funciona |
| Comparar un esquema que no es tuyo | Las vistas `DBA_` del diccionario | Solo se compara lo que podés ver, y no se dice que falte nada |

No está disponible para Oracle: conectarse con un wallet, con `tnsnames.ora` o con el usuario de Windows. Solo se probó con la versión 26ai: ni las anteriores ni los clústeres.

## Controladores

Windows se conecta a cada motor con un controlador. Cuando elegís un motor cuyo controlador falta en la PC, o usás un servidor que lo necesita, la aplicación lo dice y ofrece instalarlo. Funciona con SQL Server, PostgreSQL y Oracle.

1. **Instalar el controlador** lo descarga del sitio del fabricante: microsoft.com (10 MB), github.com (5 MB) u oracle.com (145 MB). Microsoft y Oracle piden que antes aceptes su licencia.
2. La aplicación comprueba que el archivo sea exactamente el que se publicó. Si no lo es, se borra y nunca se usa.
3. Windows pide permiso de administrador, y el controlador se instala. Lo que tenías escrito en el formulario sigue ahí.

**Prefiero hacerlo yo** muestra los pasos, que podés copiar y mandarle a quien administra la PC. También aparecen si falla la descarga o la instalación, o si se rechaza el permiso. **Comprobar de nuevo** busca el controlador cuando ya está instalado.

Para tener en cuenta:

- No se descarga nada hasta que apretás el botón, y la aplicación no busca versiones nuevas.
- Windows muestra que el programa que pide permiso es de un editor desconocido, porque no tiene firma digital.
- El controlador de Oracle va a `Oracle\instantclient_23_26`, en Archivos de programa. Si esa carpeta ya existe no se toca, y hay que instalarlo a mano. Los otros dos se quitan desde la Configuración de Windows, como cualquier programa.
- El controlador de MySQL no se instala desde acá: solo está el enlace a su página.
- La instalación todavía no se probó en una PC sin los controladores, ni con el pedido de permiso real de Windows. La descarga y las comprobaciones, sí.

## Explorar

Elegí un servidor para ver sus bases. Hasta entonces no se lee nada. Cada base se abre en sus tablas, vistas, procedimientos, funciones y triggers; en Oracle, también paquetes, tipos, secuencias y sinónimos. La barra detrás de un tamaño lo compara con el más grande.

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
- En Oracle, ver las sesiones necesita permiso para leer `GV$SESSION`, que está incluido en el rol `SELECT_CATALOG_ROLE`. Sin eso, la pestaña lo dice. En un clúster, la sesión se muestra con su instancia, como `57@2`; eso no se probó.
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
- Lo que cambia la estructura no tiene plan. En PostgreSQL y Oracle, tampoco un procedimiento ni un bloque.
- SQL Server necesita el permiso `SHOWPLAN`. PostgreSQL y Oracle, el permiso para ejecutar la consulta.
- Con filas reales, la consulta se lee hasta el final, aunque solo se muestren las filas del límite. En PostgreSQL recibís el plan en lugar de las filas, y no se informa cuántas filas cambiaron.
- En Oracle, las filas reales necesitan permiso para leer `V$SESSION` y `V$SQL_PLAN_STATISTICS_ALL`. Sin eso, la consulta no se ejecuta y dice cuál falta. Si la consulta tiene columnas que se tienen que convertir para mostrarlas, como los intervalos, recibís el plan sin las filas.
- Oracle no sugiere índices en sus planes.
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
- En MySQL y Oracle, los cambios de estructura, incluido `TRUNCATE`: se confirman al instante, junto con lo anterior.
- En Oracle, los comandos de SQL*Plus y sus variables con `&`. Los bloques entre `BEGIN` y `END` sí se envían.

Lo que no está garantizado:

- Volver atrás no devuelve los números de identidad ni de secuencias, ni deshace lo que un procedimiento hizo fuera de la base, como enviar un correo.
- Solo se mira el texto que ejecutás. Un `WHERE` que siempre se cumple, o un `DELETE` sin `WHERE` dentro de un procedimiento, no te espera.
- Cuando SQL Server no permite distinguirlas, las filas afectadas incluyen las de triggers y procedimientos, y el aviso lo dice. Con `SET NOCOUNT ON` el servidor no informa cuántas.
- En SQL Server, un procedimiento que vuelve atrás por su cuenta también termina en "revisá a mano", porque lo que vino después pudo quedar confirmado.
- En Oracle, un trigger o un procedimiento puede confirmar cambios aparte, y volver atrás no los deshace. Cuando pasa lo dice, si tu usuario puede leer `V$MYSTAT`; si no, dice que no lo puede saber.
- Oracle no informa cuántas filas cambió un bloque, y el aviso lo dice.
- En Oracle, esperar más de 30 segundos por datos que otra sesión tiene bloqueados cancela la sentencia. Necesita permiso para leer `GV$SESSION`; sin eso, sigue esperando hasta que la detengas.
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
- **Comentarios**: los de vistas, procedimientos, funciones y triggers; en Oracle, también los de paquetes y tipos.
- **Nombres automáticos**: los que el motor les pone a las restricciones y los índices cuando nadie elige uno. PostgreSQL no dice cuáles son: un nombre cuenta como automático si es exactamente el que pondría PostgreSQL.

En Oracle se compara un esquema con otro, también del mismo servidor. Además se comparan los **paquetes** (especificación y cuerpo), los **tipos**, las **secuencias** y los **sinónimos**; las vistas materializadas van con las vistas. Lo que no cuenta como diferencia:

- El nombre de cada esquema, en su propio código y sus definiciones. Una referencia a un tercer esquema sí cuenta.
- El número por el que va una secuencia. Cómo cuenta, como su incremento o su máximo, sí.
- Las comillas y las mayúsculas en un nombre que quiere decir lo mismo sin ellas: `"ID"` e `id`.

**Copiar todo** y **Exportar…** dan las diferencias de todas las bases como texto. La comparación queda ahí hasta que elijas **Limpiar** o empieces otra.

Lo que no hace:

- No compara permisos, el orden de las columnas, si una restricción o un trigger está deshabilitado, ni opciones de almacenamiento como la compresión, las particiones o el factor de relleno. Las secuencias, los tipos y los sinónimos solo se comparan en Oracle. Ahí, una restricción deshabilitada sí cuenta, y un trigger deshabilitado no.
- Un objeto cifrado, o que no tenés permiso para ver, aparece como **sin comparar**. Nunca se cuenta como igual.
- En Oracle, una tabla con particiones, de un clúster, externa, organizada como índice o con tablas anidadas también aparece como **sin comparar**, porque la aplicación no lee toda su definición.
- En Oracle, si tu usuario no ve todo lo que hay en un esquema, lo que no se ve ahí también aparece como **sin comparar**, y la comparación avisa que puede haber más diferencias. El dueño del esquema, o un usuario con el rol `SELECT_CATALOG_ROLE`, lo ve completo.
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

En la carpeta `BloodMultiSQL-Data`, al lado de `BloodMultiSQL.exe`. Si lo instalaste, es `%LOCALAPPDATA%\Programs\Blood MultiSQL\BloodMultiSQL-Data`. Actualizar y desinstalar la conservan.

| Archivo | Qué tiene |
| --- | --- |
| `config.json` | Servidores, listas, scripts elegidos, dónde están los archivos recientes y el texto de las consultas abiertas, sin resultados. También las contraseñas de los servidores, cifradas, si elegiste una [contraseña maestra](#contraseña-maestra) |
| `ledger.json` | Datos de cada base y scripts ya ejecutados |
| `queries.json` | El historial de las consultas, con su SQL, que puede tener datos sensibles. No tiene las filas que devolvieron |
| `snippets.json` | Los fragmentos |
| `runs` | El historial de las ejecuciones en varias bases. Incluye el SQL y los mensajes, que pueden tener datos sensibles. Las filas de los SELECT no se guardan. No se borra solo |

La primera vez, la aplicación copia lo que las versiones anteriores guardaban en `%APPDATA%\BloodMultiSQL` y `%LOCALAPPDATA%\BloodMultiSQL`, y las contraseñas de esta PC. Lo que había ahí no se toca ni se vuelve a usar.

Si no puede escribir al lado del `.exe`, como en `Program Files`, usa esas carpetas de Windows y lo avisa cada vez que se abre.

### Usarlo en varias PC

Tené la carpeta de la aplicación, con el `.exe` y `BloodMultiSQL-Data`, en OneDrive, Google Drive o un servicio parecido, y abrila desde ahí en cada PC. Si lo instalaste, copiá `BloodMultiSQL.exe` y `BloodMultiSQL-Data` a esa carpeta, y usá esa copia de ahí en adelante.

- **Cerrala en una PC, y dejá que termine de sincronizar antes de abrirla en la otra.** Si las dos la tienen abierta, vale lo último que se guarde. Eso incluye el registro de los [scripts ya ejecutados](#scripts-ya-ejecutados): puede faltar lo que ejecutó la otra, y no te avisaría antes de ejecutarlo de nuevo.
- Si `config.json` todavía no llegó, la aplicación lo avisa y no guarda nada. Cerrala y abrila de nuevo más tarde.
- Los archivos `.sql` no están en la carpeta: se guarda su ruta completa. Si uno no está en esta PC, la aplicación lo avisa, y su script o su pestaña quedan en su lugar.
- Cada PC necesita los [controladores](#controladores) de sus motores.
- **El servicio recibe todo lo de la tabla de arriba**: las direcciones y los usuarios de los servidores, y el SQL de las consultas abiertas y de los historiales. Nada de eso va cifrado. Solo las contraseñas.

### Contraseña maestra

Sin ella, las contraseñas de los servidores están solo en esta PC, en el Administrador de credenciales de Windows, y las escribís de nuevo en cada una. Con ella se guardan cifradas en `config.json`, y en cada PC nueva escribís solo la contraseña maestra, una vez.

La aplicación la ofrece cuando guardás la primera contraseña de un servidor, o cuando trae tu configuración de una versión anterior. Si la dejás para después, está en **Listas y servidores**, el engranaje de **Ejecutar en varias bases**, con **Contraseña maestra**.

- Necesita al menos 12 caracteres. Elegí una larga, por ejemplo varias palabras: quien consiga el archivo puede probar sin límite.
- No se guarda en ningún lado. Cada PC guarda en el Administrador de credenciales la clave que sale de ella, para tu usuario de Windows.
- **Cambiarla…** cifra todas las contraseñas de nuevo. Las otras PC van a pedir la nueva. No pide la actual, así que también es la salida si la olvidaste y una PC todavía la recuerda.
- **La olvidé**, en una PC que no la recuerda, borra las contraseñas guardadas de los servidores después de confirmar, para empezar de nuevo. No se pierde nada más.
- Si en el archivo se altera la dirección, el puerto, el usuario o la confianza en el certificado de un servidor, su contraseña no se usa, y la aplicación avisa que falta. Revisá los datos del servidor antes de escribirla de nuevo. El resto del archivo, como los ambientes y las listas, no tiene esa protección.

Cambiar la contraseña maestra no protege las copias del archivo que alguien ya tenga, ni las versiones anteriores que conservan OneDrive o Google Drive. Si creés que alguien lo consiguió, cambiá las contraseñas de los servidores.

Se probó copiando la carpeta de un lugar a otro en la misma PC, con un SQL Server local. Falta probarlo con OneDrive o Google Drive, y en dos PC de verdad.

## Rendimiento

Mediana, con el mínimo y el máximo entre paréntesis. Medido el 1/1/2027 con la versión 0.6.0:

- **PC**: AMD Ryzen 7 7445HS (6 núcleos, 12 hilos), 64 GB de memoria, disco NVMe, Windows 11 Pro 10.0.26300. El procesador estaba entre el 5 y el 9 % antes de empezar cada parte.
- **Servidores**: SQL Server 2022 (16.0.4335.5), PostgreSQL 16.16 y Oracle Database 26ai Free (23.26.4.0.0), en contenedores en la misma PC. No hay demora de red: con servidores reales, todo lo que consulta una base tarda más.
- **Drivers**: ODBC Driver 18 for SQL Server (2018.187.1.1), PostgreSQL Unicode (18.0.0.9) y el de Oracle Instant Client 23.26.

| Abrir | Milisegundos |
| --- | ---: |
| Primera vez de una copia nueva del programa, 10 veces | 396 (383 a 433) |
| Veces siguientes, 20 veces | 303 (301 a 322) |

Se cuenta desde que arranca el proceso hasta que la ventana se puede ver y responde. La primera vez después de encender la PC no se midió, y probablemente tarda más. La ventana estaba en un escritorio de Windows que no se muestra en la pantalla, y eso puede cambiar un poco este tiempo.

| Ejecuciones y consultas, en milisegundos | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| Validar, 1 base | 66 (60 a 71) | 67 (66 a 77) | 333 (323 a 344) |
| Validar, 3 bases, una por una | 152 (147 a 239) | 158 (153 a 182) | 660 (643 a 684) |
| Validar, 3 bases, de a 3 | 84 (76 a 89) | 81 (77 a 97) | 371 (349 a 392) |
| Validar, 30 bases, una por una | 1.357 (1.332 a 2.510) | 1.512 (1.488 a 1.552) | – |
| Validar, 30 bases, de a 6 | 338 (326 a 349) | 463 (435 a 484) | – |
| Ejecutar, 1 base | 68 (63 a 72) | 71 (65 a 75) | 331 (328 a 352) |
| Ejecutar, 3 bases, una por una | 137 (133 a 156) | 163 (153 a 193) | 590 (573 a 651) |
| Ejecutar, 3 bases, de a 3 | 91 (86 a 94) | 87 (85 a 104) | 380 (361 a 395) |
| Ejecutar, 30 bases, una por una | 1.168 (1.129 a 1.233) | 1.504 (1.451 a 1.599) | – |
| Ejecutar, 30 bases, de a 6 | 466 (446 a 511) | 546 (537 a 575) | – |
| Primeras 100 filas, con la conexión | 31 (29 a 33) | 40 (39 a 44) | 122 (120 a 128) |
| Primeras 100 filas, ya conectada | 7 (6 a 9) | 10 (9 a 11) | 18 (17 a 22) |
| 50.000 filas | 256 (245 a 289) | 594 (579 a 617) | 1.382 (1.358 a 1.416) |

10 vueltas, después de una que no se cuenta. Cada vuelta va en el orden contrario a la anterior, salvo que la validación siempre va antes que su ejecución. El script tiene 4 sentencias: `UPDATE`, `INSERT`, `DELETE` y `SELECT`, sobre tablas de 10.000 filas. Son tiempos del mismo código que usa la aplicación, sin dibujar la ventana. Oracle se midió solo con hasta 3 esquemas. Validar una por una en 30 bases de SQL Server tardó el doble en una vuelta de cada medición: puede ser una tarea del servidor que llega después de cierta cantidad de trabajo, pero no se confirmó.

| Bases grandes, en milisegundos | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| Ver sus objetos en Explorar | 107 (103 a 109) | 736 (708 a 760) | 538 (515 a 1.033) |
| Leer los nombres para el editor | 270 (261 a 280) | 342 (324 a 367) | 1.177 (1.158 a 2.076) |
| Leer dos bases para compararlas | 1.298 (1.236 a 2.058) | 1.960 (1.779 a 2.061) | 4.646 (4.510 a 5.843) |
| Compararlas, ya leídas | 7 (6 a 10) | 7 (6 a 12) | 6 (5 a 8) |

10 vueltas. Cada base tiene 2.000 tablas de 10 columnas, 500 vistas y 500 procedimientos de unas 100 líneas, y las dos se diferencian en una columna.

| Memoria, en MB | Privada | En la memoria física |
| --- | ---: | ---: |
| Recién abierta | 163 (162 a 163) | 125 (125 a 126) |
| Con un servidor y una base abiertos en Explorar | 168 (166 a 168) | 130 (130 a 131) |
| Pico al validar en 30 bases, de a 6 | 192 (190 a 193) | 139 (137 a 140) |
| Después de 1 validación | 188 (187 a 189) | 134 (134 a 135) |
| Después de 5 validaciones | 191 (189 a 191) | 136 (136 a 136) |
| Pico al ejecutar en 30 bases, de a 6 | 195 (193 a 195) | 142 (142 a 143) |
| Con 50.000 filas en pantalla, primera vez | 209 (208 a 210) | 156 (156 a 156) |
| Después de cerrarlas | 192 (188 a 194) | 141 (141 a 141) |
| Con 50.000 filas en pantalla, quinta vez | 209 (202 a 216) | 164 (160 a 170) |
| Después de cerrarlas, y 30 segundos más tarde | 194 (188 a 203) | 149 (145 a 156) |

5 sesiones, con SQL Server. "Privada" es la que usa solo la aplicación, y es la del README. "En la memoria física" cuenta también la que comparte con otros programas, como las bibliotecas de Windows, y deja afuera lo que Windows pasó al disco.

| Memoria privada con bases grandes, en MB | SQL Server | Oracle |
| --- | ---: | ---: |
| Con una base grande abierta en Explorar | 169 (166 a 169) | 177 (173 a 178) |
| Con 50.000 filas en pantalla, primera vez | 194 (192 a 195) | 213 (211 a 214) |
| Con 50.000 filas en pantalla, quinta vez | 207 (203 a 208) | 239 (236 a 241) |
| Después de cerrarlas | 193 (189 a 195) | 221 (218 a 223) |
| Pico al comparar dos bases grandes | 233 (231 a 239) | 315 (313 a 317) |
| Con la comparación en pantalla | 217 (212 a 218) | 255 (254 a 260) |

5 sesiones por motor, haciendo todo en ese orden. Con PostgreSQL no se midió.

Para tener en cuenta:

- Estos tiempos no se pueden comparar con los publicados para la versión 0.5.0: esta vez la PC estaba más lenta. Medidas por turnos el mismo día, las dos versiones tardaron casi lo mismo.
- Cerrar un resultado grande no devuelve toda su memoria. En otra prueba, con la versión 0.5.0, ejecutar 120 veces una consulta de 50.000 filas en la misma pestaña pasó de 213 MB, después de 10 veces, a 255 MB. Con 100 filas no crece. Cerrar la aplicación libera todo.
- Los programas que leen la ventana, como un lector de pantalla, hacen crecer su memoria: con la versión 0.5.0, leerla entera 90 veces sumó 25 MB.
- La medición se hizo dos veces, y las medianas cambiaron hasta un 7 %, o cerca de 1 ms en los tiempos más cortos. Las ejecuciones en Oracle se cronometraron de otra forma la primera vez, así que no entran en esa comparación.

Para repetirla, con los contenedores y la contraseña de las [pruebas](#pruebas):

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
.\blood.cmd build bmsql.measure.main -o ..\bin\measure.exe
powershell -ExecutionPolicy Bypass -File tests\measure.ps1
```

Tarda una media hora, y abre y cierra la ventana muchas veces. Crea las bases `measure_01` a `measure_30`, `measure_large_1` y `measure_large_2` en los contenedores, en Oracle los esquemas `BM_1` a `BM_3`, y tres contraseñas en el Administrador de credenciales (`BloodMultiSQL/measure/9001` a `9003`), y borra todo al final. **Si esas bases o esquemas ya existen, los elimina.** Los resultados quedan en `bin\measure`.

## Pruebas

```powershell
.\blood.cmd test
```

Las de integración prueban la ejecución, la comparación, el explorador, las consultas, los planes, las sesiones y las sugerencias contra SQL Server, PostgreSQL y Oracle en Docker. **Borran y vuelven a crear las bases `bm_1` a `bm_3` de esos contenedores, y los usuarios `bm_reader` y `bm_poor`. En Oracle, los esquemas `BM_1` a `BM_3`, `BM_READER` y `BM_POOR`.** Usar la imagen de SQL Server implica aceptar la licencia de Microsoft, y usar la de Oracle, la de Oracle.

Hacen falta Git y los controladores de los tres motores. Si el de Oracle no está instalado, esa parte cuenta como error.

1. Copiá `tests/.env.example` como `tests/.env` y poné una contraseña.
2. Levantá los contenedores. Oracle tarda más que los otros hasta que se puede usar:

   ```powershell
   docker compose -f tests/docker-compose.yml up -d
   ```

3. Compilá la prueba:

   ```powershell
   .\blood.cmd build bmsql.integration.main -o ..\bin\integration.exe
   ```

4. Corré `sh tests/integration.sh` desde Git Bash. Tarda unos 12 minutos.

Los controladores que instala la aplicación tienen su propia prueba, que los descarga y los comprueba de verdad, unos 160 MB, sin instalar ninguno. Conviene correrla antes de publicar una versión, porque las direcciones pueden dejar de funcionar:

```powershell
.\blood.cmd build bmsql.integration.drivers.main -o ..\bin\drivers.exe
.\bin\drivers.exe | Out-Host
```

`BMSQL_CONFIG` cambia la carpeta de datos, `BMSQL_LANG` fuerza el idioma (`en` o `es`) y `BMSQL_THEME` el tema (`light` o `dark`). `BMSQL_DRIVERS=missing` esconde los controladores instalados, y mientras esté puesta no se instala ninguno.
