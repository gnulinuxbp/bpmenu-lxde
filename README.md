# BPMenu LXDE

![BPMenu LXDE](images/2.png)

[English](#english) · [Español](#español) · [Gallery / Galería](#gallery--galería)

---

## English

Native start menu plugin for LXPanel (LXDE) with seven interchangeable layouts. Fast and light, written in C with GTK3, with no external menus or heavy frameworks.

BPMenu LXDE is a fork of [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) by Andres Cortez. It keeps the original Classic layout and adds new layouts, resizing, recent items, editable shortcuts and a translation system.

---

### Features

#### Seven layouts
Pick the one you like in **Configure** and it applies right away:

| Layout | What it looks like |
|---|---|
| **Classic** | The original: categories on the left, Favorites and shortcuts on the right, Run and Log out in the footer. |
| **Tiles** | Shortcut rail, searchable A to Z list with a category selector, and a Favorites tile grid. |
| **Centered** | Home page with Pinned (favorites) and Recommended (recent) apps, plus an All apps page with category chips. |
| **Fullscreen** | Covers the whole monitor with a tile grid, category chips and an All / Favorites / Recent switch. |
| **Cascade** | Native cascading menu: Favorites, Recent, Places and one submenu per category. |
| **Tabbed** | Bottom tab bar with Favorites, Applications, Recent and Leave. |
| **Sidebar** | User bar, category list on the side (with Favorites, Recent and All applications) and the app list next to it. |

#### Appearance
- Panel button with the `start-here` icon of the active theme, or a custom one (PNG, SVG, XPM)
- Popup window using the GTK3 theme background, rounded corners and a slightly different tone on the side areas
- Adapts to light and dark themes
- Sizes scale with the system DPI, font size and the monitor work area, so it fits small screens

#### Resizable menu
- Drag the corner grip to resize the menu; it moves to the corner farthest from the panel
- Width and height are saved separately for each layout and can also be typed in **Configure**
- Tile grids reflow as you resize: more or fewer tiles per row
- Not available in Fullscreen and Cascade

#### Open and close
- **Click** the panel button to open and close
- **Super key (⊞)** opens and closes too, if enabled in Settings (disabled by default, it can clash with other Super+key shortcuts)
- **Escape** closes the menu

#### Search
- Search box on every layout, filters by name and description as you type
- **Enter** launches the first match, **↓** and **↑** move through the results
- Arrow keys and **Enter** also move through the tile grids in Centered and Fullscreen

#### Favorites and recent
- Right click any application to add or remove it from Favorites
- Recent items remember the apps you launch (up to 30 stored, 0 to 30 shown, configurable)

#### Right click on any application
1. **Properties**: information of the `.desktop` file through PCManFM
2. **Add to desktop**: creates a launcher on the Desktop
3. **Add / Remove from favorites**

#### Shortcuts
- Folder shortcuts that you can fully edit: add, edit, remove, reorder and restore defaults
- Accepts folders, `~/` paths, addresses (URIs) and special names: `@home`, `@documents`, `@pictures`, `@music`, `@videos`, `@downloads`
- Each shortcut has its own name and icon

#### Run and Log out
- **Run...** opens a dialog to type and execute any command
- **Log out** calls `lxde-logout`

#### Updates by itself
- If you install or remove a program, the menu detects it and refreshes in a couple of seconds, no need to restart the panel

#### Application descriptions
- Hover an application to see its description in a tooltip

#### Fullscreen background
- Automatic (the wallpaper set in pcmanfm), a custom image or a solid color
- Adjustable dimming and optional blur

#### Settings
Right click the panel button → **Configure**. Four tabs:
- **Menu**: layout, list icon size (16 to 48), grid columns (0 = automatic), recent items to remember, open categories on mouse hover, menu width and height
- **Shortcuts**: the shortcut editor
- **Fullscreen background**: mode, image, dimming and blur
- **General**: panel button icon, Super key shortcut and language

---

### Configuration files

Settings, favorites and recent items are stored in:

```
~/.config/bpmenu-lxde/config.ini
~/.config/bpmenu-lxde/favorites.txt
~/.config/bpmenu-lxde/recent.txt
```

The folder is created the first time the menu runs. If you used classic-menu before, its files in `~/.config/classic-menu/` are copied over automatically.

---

### Language

The interface follows your system language, or you can choose one in **Configure → General**. English and Spanish are included, and any other translation you install shows up in the list automatically.

Translations are standard gettext files in the `lang/` folder. To add one:

```bash
make pot
cp lang/bpmenu-lxde.pot lang/xx.po
```

Translate `xx.po`, then run `make` and `sudo make install`. To refresh existing translations after the source changes, run `make update-po`.

---

### Installation

#### Requirements

On Debian, Ubuntu and derivatives:

```bash
sudo apt install build-essential pkg-config gettext libgtk-3-dev lxpanel-dev libfm-gtk3-dev libx11-dev
```

#### Build and install

```bash
make
sudo make install
```

For 32-bit systems:

```bash
make ARCH=i386
sudo make install ARCH=i386
```

The plugin is installed as `bpmenu-lxde.so` in the LXPanel plugin directory and the translations in `/usr/share/locale`. The 32-bit and 64-bit builds are **not interchangeable**.

#### Add it to the panel

Restart the panel so it detects the plugin:

```bash
killall lxpanel; lxpanel --profile LXDE &
```

Then:

1. Right click an empty area of the panel
2. **Add / Remove Panel Items**
3. Click **Add**
4. Select **BPMenu LXDE** from the list
5. Click **Add** → **Close**

To move the button, select **BPMenu LXDE** in that same dialog and use the **Up** and **Down** buttons.

---

### About this fork

BPMenu LXDE started as a fork of [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) by Andres Cortez. The original author's work is the base of the Classic layout, the app loading, search, favorites and the Super key handling. Everything else (the other six layouts, resizing, recent items, editable shortcuts, scaling and the translation system) was added in this fork.

---

## Español

Plugin nativo de LXPanel (LXDE) que agrega un menú de inicio con siete diseños intercambiables. Rápido y liviano, escrito en C con GTK3, sin depender de menús externos ni frameworks pesados.

BPMenu LXDE es un fork de [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) de Andres Cortez. Conserva el diseño Clásico original y suma nuevos diseños, cambio de tamaño, elementos recientes, atajos editables y un sistema de traducciones.

---

### Características

#### Siete diseños
Elegí el que más te guste en **Configurar** y se aplica al instante:

| Diseño | Cómo es |
|---|---|
| **Clásico** | El original: categorías a la izquierda, Favoritos y atajos a la derecha, Ejecutar y Salir en el pie. |
| **Mosaicos** | Columna de atajos, lista alfabética con buscador y selector de categorías, y cuadrícula de Favoritos. |
| **Centrado** | Página de inicio con Anclados (favoritos) y Recomendados (recientes), y una página de Todas las aplicaciones con categorías. |
| **Pantalla completa** | Cubre todo el monitor con una cuadrícula de mosaicos, categorías y un selector Todas / Favoritos / Recientes. |
| **En cascada** | Menú nativo en cascada: Favoritos, Recientes, Lugares y un submenú por categoría. |
| **Con pestañas** | Barra de pestañas inferior con Favoritos, Aplicaciones, Recientes y Salir. |
| **Barra lateral** | Barra de usuario, lista de categorías al costado (con Favoritos, Recientes y Todas las aplicaciones) y la lista de apps al lado. |

#### Apariencia
- Botón en el panel con el ícono `start-here` del tema activo, o uno personalizado (PNG, SVG, XPM)
- Ventana emergente con el fondo del tema GTK3, esquinas redondeadas y áreas laterales en un tono ligeramente distinto
- Se adapta a temas claros y oscuros
- Los tamaños se escalan según el DPI del sistema, el tamaño de fuente y el área útil del monitor, así que entra en pantallas chicas

#### Menú redimensionable
- Arrastrá el tirador de la esquina para cambiar el tamaño; se ubica en la esquina más lejana al panel
- El ancho y el alto se guardan por separado para cada diseño y también se pueden escribir en **Configurar**
- Las cuadrículas de mosaicos se reacomodan al cambiar el tamaño: más o menos mosaicos por fila
- No disponible en Pantalla completa ni En cascada

#### Abrir y cerrar
- **Clic** en el botón del panel abre y cierra
- **Tecla Super (⊞)** también abre y cierra, si se activa en Ajustes (desactivada por defecto, puede chocar con otros atajos Super+tecla)
- **Escape** cierra el menú

#### Buscador
- Campo de búsqueda en todos los diseños, filtra por nombre y descripción mientras escribís
- **Enter** lanza la primera coincidencia, **↓** y **↑** recorren los resultados
- Las flechas y **Enter** también recorren las cuadrículas en Centrado y Pantalla completa

#### Favoritos y recientes
- Clic derecho sobre cualquier aplicación para agregarla o quitarla de favoritos
- Los recientes recuerdan las apps que lanzás (hasta 30 guardadas, de 0 a 30 visibles, configurable)

#### Clic derecho en cualquier aplicación
1. **Propiedades**: información del archivo `.desktop` vía PCManFM
2. **Añadir al escritorio**: crea un lanzador en el Escritorio
3. **Agregar / Quitar de favoritos**

#### Atajos
- Atajos a carpetas totalmente editables: agregar, editar, quitar, reordenar y restaurar valores
- Aceptan carpetas, rutas con `~/`, direcciones (URI) y nombres especiales: `@home`, `@documents`, `@pictures`, `@music`, `@videos`, `@downloads`
- Cada atajo tiene su propio nombre e ícono

#### Ejecutar y Salir
- **Ejecutar...** abre un diálogo para escribir y ejecutar cualquier comando
- **Salir** llama a `lxde-logout`

#### Se actualiza solo
- Si instalás o desinstalás un programa, el menú lo detecta y se actualiza en un par de segundos, sin reiniciar el panel

#### Descripción de aplicaciones
- Al dejar el mouse sobre una aplicación se muestra su descripción en un tooltip

#### Fondo de pantalla completa
- Automático (el fondo configurado en pcmanfm), una imagen personalizada o un color sólido
- Oscurecimiento ajustable y desenfoque opcional

#### Ajustes
Clic derecho en el botón del panel → **Configurar**. Cuatro pestañas:
- **Menú**: diseño, tamaño de íconos de lista (16 a 48), columnas de la cuadrícula (0 = automático), recientes a recordar, abrir categorías al pasar el mouse, ancho y alto del menú
- **Atajos**: el editor de atajos
- **Fondo de pantalla completa**: modo, imagen, oscurecimiento y desenfoque
- **General**: ícono del botón del panel, atajo con la tecla Super e idioma

---

### Archivos de configuración

Los ajustes, los favoritos y los recientes se guardan en:

```
~/.config/bpmenu-lxde/config.ini
~/.config/bpmenu-lxde/favorites.txt
~/.config/bpmenu-lxde/recent.txt
```

La carpeta se crea la primera vez que se abre el menú. Si antes usabas classic-menu, sus archivos de `~/.config/classic-menu/` se copian automáticamente.

---

### Idioma

La interfaz sigue el idioma del sistema, o podés elegir uno en **Configurar → General**. Vienen incluidos inglés y español, y cualquier otra traducción que instales aparece sola en la lista.

Las traducciones son archivos gettext estándar en la carpeta `lang/`. Para agregar una:

```bash
make pot
cp lang/bpmenu-lxde.pot lang/xx.po
```

Traducí `xx.po`, y después ejecutá `make` y `sudo make install`. Para actualizar las traducciones existentes cuando cambia el código, usá `make update-po`.

---

### Instalación

#### Requisitos

En Debian, Ubuntu y derivados:

```bash
sudo apt install build-essential pkg-config gettext libgtk-3-dev lxpanel-dev libfm-gtk3-dev libx11-dev
```

#### Compilar e instalar

```bash
make
sudo make install
```

Para sistemas de 32 bits:

```bash
make ARCH=i386
sudo make install ARCH=i386
```

El plugin se instala como `bpmenu-lxde.so` en el directorio de plugins de LXPanel y las traducciones en `/usr/share/locale`. Las versiones de 32 y 64 bits **no son intercambiables**.

#### Agregarlo al panel

Reiniciá el panel para que detecte el plugin:

```bash
killall lxpanel; lxpanel --profile LXDE &
```

Luego:

1. Clic derecho en un lugar vacío del panel
2. **Agregar / Quitar elementos del panel**
3. Clic en **Agregar**
4. Seleccioná **BPMenu LXDE** de la lista
5. Clic en **Agregar** → **Cerrar**

Para mover el botón, seleccioná **BPMenu LXDE** en ese mismo diálogo y usá los botones **Subir** y **Bajar**.

---

### Sobre este fork

BPMenu LXDE nació como un fork de [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) de Andres Cortez. El trabajo del autor original es la base del diseño Clásico, la carga de aplicaciones, la búsqueda, los favoritos y el manejo de la tecla Super. Todo lo demás (los otros seis diseños, el cambio de tamaño, los recientes, los atajos editables, el escalado y el sistema de traducciones) se agregó en este fork.

---

## Gallery / Galería

![BPMenu LXDE](images/1.png)
![BPMenu LXDE](images/3.png)
![BPMenu LXDE](images/4.png)

---

## License / Licencia

BPMenu LXDE is distributed under the GNU GPL version 3 or later (GPL-3.0-or-later). It is a fork of [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) by Andres Cortez. The full text is in the [LICENSE](LICENSE) file.

BPMenu LXDE se distribuye bajo la licencia GNU GPL versión 3 o posterior (GPL-3.0-or-later). Es un fork de [classic-menu](https://gitlab.com/AnddyCort/classic-menu/) de Andres Cortez. El texto completo está en el archivo [LICENSE](LICENSE).

Copyright (C) 2026 Andres Cortez · Copyright (C) 2026 GNULinuxBP
