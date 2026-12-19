# Kuroko Engine 

Motor gráfico 3D desarrollado desde cero como proyecto para la asignatura de Motores de videojuegos.

* **Repositorio de GitHub:** [https://github.com/Katy-9/Engine](https://github.com/Katy-9/Engine)

### Integrantes del Grupo
* Queralt Escutia — [Keral06](https://github.com/Keral06)
* Sofía Giner — [Katy-9](https://github.com/Katy-9)
* Joel Martínez — [Jowey7](https://github.com/Jowey7)

---

## 🚀 Cómo Usar el Motor

### Controles de la Cámara (Viewport)
* **Orbital (ALT + Clic Izquierdo + Mover ratón):** Rota la cámara alrededor del objeto seleccionado o del pivote central.
* **Free Look (Clic Derecho + Mover ratón):** Permite mirar libremente alrededor del escenario.
* **Movimiento (W, A, S, D):** Desplaza la cámara hacia adelante, atrás y a los lados mientras mantienes pulsado el Clic Derecho.
* **Panorámica (Clic Central / Rueda pulsada + Mover ratón):** Desplaza la cámara vertical y horizontalmente.
* **Zoom (Rueda del ratón):** Acerca o aleja la vista del punto de interés.
* **Centrar (Tecla F):** Encuadra y centra la cámara automáticamente en el objeto que tengas seleccionado en la jerarquía.
* **Velocidad Turbo (Shift Izquierdo/Derecho):** Duplica la velocidad de movimiento de la cámara al combinarlo con las teclas WASD.

### Selección y Jerarquía
* **Selección con el ratón:** Haz clic sobre cualquier GameObject en el Viewport para seleccionarlo. La selección se resuelve lanzando un rayo (raycast) contra un Octree, que descarta ramas enteras del espacio en vez de comprobar cada malla una a una. El objeto seleccionado se resalta con un contorno (AABB) amarillo.
* **Ventana Hierarchy**: Muestra el árbol de GameObjects. Permite:
  * **Crear vacío:** GameObject > Create Empty o clic derecho > Create Empty Child para crear un hijo dentro de otro objeto.
  * **Reparent (cambiar de padre):** arrastra y suelta un objeto sobre otro de la jerarquía para hacerlo su hijo, o suéltalo en el hueco vacío de abajo para devolverlo al Root.
  * **Renombrar (doble clic o F2):** aparece un campo de texto editable sobre el nombre del objeto.

### Inspector

Con un GameObject seleccionado, el Inspector permite editar en tiempo real:

* **Activo/Inactivo** y **Nombre** del GameObject.
* **Transform:** posición, rotación (en ángulos de Euler, con conversión automática a quaternion) y escala.
* **Mesh:** elegir o arrastrar y soltar ("drag and drop") cualquier malla ya importada en el proyecto; muestra UUID, nº de vértices/índices/triángulos y cuántos GameObjects la referencian. Checkboxes para ver Wireframe, normales de vértice y normales de cara.
* **Texture (Material):** elegir o arrastrar y soltar cualquier textura importada; muestra tamaño, previsualización, tinte de color y cuántos GameObjects la usan.
* **Camera:** si el objeto tiene una cámara, permite ajustar FOV, near/far plane y si dibuja su frustum; indica si es la cámara principal (la que se usa para el frustum culling).

### Frustum Culling y Octree (ventana Configuration)
* **Frustum culling:** actívalo/desactívalo, y elige si recorta con la cámara del editor o con la cámara de juego.
* **Octree:** estructura de aceleración que indexa las AABB de las mallas de la escena y se reconstruye solo cuando algo relevante cambia. Se puede visualizar activando "Show octree" (dibuja las cajas del árbol) y "Show debug raycast" (dibuja el rayo del último clic de selección).
* **Mesh AABBs:** muestra la caja de cada malla, en verde si es visible tras el culling y en rojo si ha sido descartada.
* El panel muestra en vivo cuántos objetos se dibujan, cuántos se descartan, y nº de nodos/objetos/tests del octree.

### Gestión de Recursos (ventana Assets)
* **Explorador de carpetas:** navega por Assets/ viendo un listado con icono por tipo ([DIR], [FBX], [IMG], [SCN]) y tamaño de fichero.
* **Importar por drag and drop:** arrastra archivos .fbx o de textura (.png, .dds, .tga, .jpg, .bmp) directamente a la ventana del motor; también puedes soltar un .fbx o .png/.dds sobre el Viewport para cargarlo o aplicarlo como textura al objeto seleccionado, y soltar un .json para cargar esa escena.
* **Opciones de importado**, guardadas como información .meta junto a cada asset:
  * **Texturas:** filtrado (Nearest / Linear / Trilinear con mipmaps), wrapping (Repeat / Clamp / Mirrored) y flip X/Y.
  * **Modelos:** escala global, eje "up" (Y o Z), e ignorar cámaras/luces del FBX al importar.
  * **Botón "Apply & Reimport":** para regenerar el recurso en Library/ con las nuevas opciones.
* **Borrado de assets:** al borrar un fichero desde la ventana, se eliminan también su .meta y todo lo generado para él en Library/. Si algún GameObject de la escena todavía lo usa, el borrado se bloquea con un aviso.
* **Library/:** se regenera al arrancar a partir de Assets/ + los ficheros .meta; los modelos, mallas y texturas se guardan ahí en un formato binario propio (ver LibraryFormats.h/.cpp).
* **Ventana Resources:** lista todos los recursos (mallas y texturas) actualmente en memoria, con su UUID y el número de GameObjects que los referencian (conteo de referencias: cada recurso se carga una única vez en memoria sin importar cuántos objetos lo usen).
### Serialización y Play / Pause / Stop
* **Guardar escena (Ctrl + S) y cargar escena (menú File)**, en un formato JSON propio.
* **Play / Pause / Stop (botones en la barra superior):** al pulsar Play se toma una foto (snapshot) completa de la escena; al pulsar Stop, la escena se restaura exactamente a como estaba antes de darle a Play.

### Otras ventanas
* **Consola de Logs:** mensajes de inicialización, advertencias y errores del motor y de las librerías externas.
* **Configuration:** framerate, memoria del proceso, hardware/versiones de librerías (SDL, OpenGL, DevIL, Assimp, ImGui, GLM), tamaño de ventana, VSync, velocidad de cámara, etc.
* **Maximizar Viewport (tecla Espacio):** oculta el resto de paneles para centrarte en la escena.

---

## ✨ Funcionalidades Extra

* **Soporte Híbrido de Texturas (Incuidas y Externas):** El importador basado en Assimp es capaz de detectar y descomprimir texturas incrustadas en el modelo FBX
* **Generación de Figuras Primitivas:** El motor cuenta con un generador de figuras para crear geometrías tridimensionales (esferas, cubos, planos, cilindros, conos y pirámides).
* **Función de duplicado y delete:** El motor cuenta con os atajos `Ctrl + D` para duplicar y `Supr` para eliminar game objects
* **Wireframe:** En las opciones del mesh aparte de las normales se puede ver también el wireframe del objeto 3D
* **Rename objects:** Haciendo doble click en cualquier objeto de la hierarchy te sale un cuadradito donde puedes renombrar el objeto
* **Undo / Redo generalizado**: Ctrl + Z deshace y Ctrl + Y rehace. A diferencia de un simple historial de transformaciones, el sistema guarda una foto completa de la escena antes de cada acción, por lo que cubre también la creación, el borrado, el duplicado y el reparenting de GameObjects, no solo mover/rotar/escalar.
* **Selección múltiple:** (Ctrl + Clic) Permite agrupar varios GameObjects (en el Viewport o en la Hierarchy) y aplicarles acciones conjuntas: mover todo el grupo con el gizmo, duplicarlo o borrarlo entero de una vez.
* **Ventana Stats:** Ventana dedicada a visualizar el impacto real del Frustum Culling y el Octree: objetos dibujados vs. descartados, nodos del árbol y tests de intersección por frame, útil para comprobar que la optimización realmente reduce el trabajo de dibujado.
---

## 💡 Comentarios Adicionales para el Profesor

* **Arquitectura:** El motor está estructurado bajo un patrón de módulos independientes (`ModuleWindow`, `ModuleInput`, `ModuleRenderer3D`, `ModuleCamera3D`, `ModuleScene`, `ModuleImporter` y `ModuleEditor`) controlados por una clase central (`Application`), lo que facilita la escalabilidad y el mantenimiento del bucle principal.
* **Gestión de Memoria:** Se implementa un sistema estricto de destrucción en cascada (`CleanUp` y destructores recursivos) tanto en la jerarquía de `GameObjects` y sus componentes como en el caché de texturas para evitar memory leaks.
* **Undo/Redo basado en snapshots:** En lugar de un patrón de comandos con una clase por tipo de acción, el Undo/Redo reutiliza el mismo serializador JSON de la escena que ya se usaba para restaurar el estado al salir de Play.
