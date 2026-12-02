# Menú Clásico para LXPanel

Plugin nativo de LXPanel que agrega un menù de inicio con un estilo familiar en tu panel de LXDE. Hecho para tener un lanzador funcional y liviano, sin depender de menús externos ni frameworks pesados. Escrito en C con GTK3.

---

## Novedades 08/09/2026

- **Resaltado unificado**: categorías, Todas las apps, apps de categoría y Favoritos ahora usan el mismo estilo de resaltado (sombra interior sobre el color del tema, sin el azul de selección de GTK) tanto al pasar el mouse como en el menú contextual (clic derecho).
- **Botones consistentes**: Todas las apps, Favoritos, Ejecutar, Salir y los accesos directos comparten ahora el mismo estilo de hover/activo.
- **Navegación con flechas en el buscador**: escribiendo en el buscador, ↓/↑ mueven la selección entre resultados sin sacar el foco de la barra de búsqueda; Enter abre el resaltado.
- **Buscar cierra categorías abiertas**: si había una categoría o Favoritos desplegado, escribir en el buscador lo cierra automáticamente.
- **Atajo de teclado Super desactivado por defecto**: podía entrar en conflicto con otros atajos Super+combo del entorno (LXHotKey, etc.). Se puede reactivar en Ajustes, con una advertencia.
- **Nuevo: paquetes `.deb`**: instalación en un solo paso (ver "Instalación vía `.deb`" más abajo) — probado de punta a punta en una máquina limpia.

## Novedades 27/08/2026

- **Clic para abrir y cerrar categorías**: antes las categorías solo se desplegaban al pasar el mouse por encima. Ahora, además de eso, el clic también permite cerrar o volver a abrir la categoría.
- **Clic derecho ya no cierra la categoría**: se corrigió un error donde, con una categoría abierta, hacer clic derecho sobre una aplicación de la lista cerraba esa categoría.
- **Selección de idioma corregida**: se solucionó un error donde el idioma del panel podía mezclarse o no coincidir correctamente. Ahora se aplica bien tanto en modo automático como al elegirlo manualmente.
- **Tamaño del ícono del panel corregido**: el tamaño configurado ahora se aplica y se adapta correctamente, sin afectar el tamaño ni la posición de los demás elementos del panel.
- Limpieza de código muerto.

## Características

### Apariencia
- Botón en el panel con el ícono `start-here` del tema activo, o uno personalizado (PNG, SVG, XPM)
- Ventana emergente con el fondo del tema GTK3, esquinas redondeadas y área izquierda en tono ligeramente distinto
- Se adapta automáticamente a temas claros y oscuros

### Abrir y cerrar el menú
- **Clic** en el botón del panel abre y cierra
- **Tecla Super (⊞)** también abre y cierra, si se activa en Ajustes (desactivada por defecto — podía chocar con otros atajos Super+combo del entorno)
- **Escape** cierra el menú desde el teclado

### Organización
- Columna izquierda: categorías (Internet, Multimedia, Oficina, Gráficos, etc.) con sus íconos
- **Pasar el mouse** sobre una categoría muestra sus aplicaciones a la derecha
- Al pasar el mouse sobre una app, se resalta para indicar cuál vas a abrir
- Al mover el mouse fuera del área, el panel derecho vuelve a los accesos directos automáticamente
- Botón **Todas las apps** para ver la lista completa en orden alfabético
- Columna derecha: botón **Favoritos** arriba y accesos directos a carpetas debajo

### Se actualiza solo
- Si instalás o desinstalás un programa, el menú lo detecta automáticamente y se actualiza en segundos, sin necesidad de reiniciar el panel

### Descripción de aplicaciones
- Al mantener el mouse sobre una aplicación se muestra su descripción en un tooltip

### Buscador
- Campo de búsqueda en la parte superior, filtra por nombre y descripción en tiempo real
- **Enter** lanza la primera coincidencia · **↓** y **↑** para navegar resultados

### Favoritos
- Botón **Favoritos** en la parte superior de la columna derecha
- Pasar el mouse sobre el botón muestra la lista
- Clic derecho sobre cualquier aplicación para agregarla o quitarla de favoritos

### Clic derecho en cualquier aplicación
Muestra tres opciones:
1. **Propiedades** — información del archivo .desktop vía PCManFM
2. **Añadir al escritorio** — crea un acceso directo en el Escritorio
3. **Agregar / Quitar de favoritos**

### Ejecutar
- Botón **Ejecutar...** en el pie del menú, a la izquierda
- Abre un diálogo para escribir y ejecutar cualquier comando

### Ajustes
Clic derecho en el botón del panel → **Configurar**:
- Cambiar el ícono del botón del panel
- Activar o desactivar el atajo de teclado con la tecla Super
- Elegir idioma: **Automático** (según el sistema), **Español** o **English**

---

## Archivo de configuración

Los ajustes (ícono del panel, atajo de teclado) y los favoritos se guardan en:

```
~/.config/classic-menu/config.ini
~/.config/classic-menu/favorites.txt
```

Es decir, en `/home/<usuario>/.config/classic-menu/`. Se crea automáticamente la primera vez que se abre el menú.

---

## Idioma

La interfaz del menú soporta **español e inglés** y cambia automáticamente según el idioma configurado en el sistema.
---

## Instalación vía `.deb` (recomendada)

Hay un paquete `.deb` por arquitectura, con todo incluido (`.so`) y sin pasos manuales: agrega el plugin al panel solo y reinicia lxpanel.

**x86_64 (64 bits):**
```bash
sudo dpkg -i classic-menu_1.0.0_amd64.deb
```

**i386 (32 bits):**
```bash
sudo dpkg -i classic-menu_1.0.0_i386.deb
```

Si falta alguna dependencia, `sudo apt install -f` la resuelve. Probado de punta a punta en una máquina limpia (sin el plugin instalado antes): el menú aparece en el panel automáticamente, sin tocar nada más.

---

## Instalación manual (.so precompilado)

Hay un `.so` precompilado para cada arquitectura — **no son intercambiables**

**En sistemas x86_64 (64 bits):** copiar `classic-menu.so` como `classic-menu.so` en el directorio de plugins:
```bash
sudo cp classic-menu.so /usr/lib/x86_64-linux-gnu/lxpanel/plugins/
```

**En sistemas i386 (32 bits):** copiar `classic-menu-i386.so`, pero **renombrándolo a `classic-menu.so`**
```bash
sudo cp classic-menu-i386.so /usr/lib/i386-linux-gnu/lxpanel/plugins/classic-menu.so
```

Reiniciar el panel para que detecte el plugin:

```bash
killall lxpanel; lxpanel --profile LXDE &
```

Luego agregar el plugin desde la interfaz:

1. Click derecho en cualquier parte vacía del panel
2. **Agregar / Quitar elementos del panel**
3. Click en **Agregar**
4. Seleccionar **Menú Clásico** de la lista
5. Click **Agregar** → **Cerrar**

Para cambiar la posición del botón en el panel, en ese mismo diálogo seleccionar **Menú Clásico** y usar los botones **↑ Subir** y **↓ Bajar** para acomodarlo donde se quiera.

---

## Compilar desde código fuente

### Compilar 64 bits

```bash
make
```
### Compilar 32 bits

```bash
make ARCH=i386
```

---

## Licencia

classic-menu se distribuye bajo la licencia GNU GPL versión 3 o posterior (GPL-3.0-or-later). El texto completo está en el archivo [LICENSE](LICENSE).
