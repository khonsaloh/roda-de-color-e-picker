# rueda_color

Selector de color y cuentagotas minimalista para X11 escrito en **C puro (`Xlib`)**, sin dependencias de GTK, Qt ni herramientas externas como `yad` o `xclip`.

## Características

- **Binario ultra-ligero (~20 KB):** Compila directamente contra `libX11` y `libm`.
- **Rueda cromática + cuentagotas simultáneos:**
  - Haz clic o arrastra dentro de la rueda HSV y su barra de brillo.
  - Haz clic o arrastra **fuera de la ventana** para capturar cualquier píxel de tu pantalla en tiempo real.
  - Arrastra desde el **fondo oscuro** para mover la ventana libremente.
- **Confirmación rápida:** Doble clic en cualquier color (dentro o fuera de la ventana), clic en el rectángulo inferior o tecla `Enter` para copiar `#RRGGBB` al portapapeles `CLIPBOARD` e imprimirlo en terminal.
- **Modo directo por terminal (`-p`):** Captura un píxel de pantalla con cursor de cruz sin abrir ventana gráfica.

---

## Instalación

### Nix / NixOS (Flakes)
Ejecútalo directamente sin instalar o añádelo a tu perfil:
```sh
nix run github:khonsaloh/roda-de-color-e-picker
nix profile install github:khonsaloh/roda-de-color-e-picker
```

### Debian / Ubuntu / Linux Mint (`.deb`)
Descarga el paquete `.deb` para tu arquitectura (`amd64` o `arm64`) desde [Releases](../../releases) e instálalo:
```sh
sudo apt install ./rueda_color_1.0.0_amd64.deb
```

### Arch Linux / Manjaro
Descarga el paquete `.pkg.tar.zst` desde [Releases](../../releases) e instálalo con `pacman`, o compílalo localmente con `makepkg`:
```sh
sudo pacman -U rueda_color-1.0.0-1-x86_64.pkg.tar.zst
```

### Void Linux
Puedes compilar e instalar el paquete usando `xbps-src` con la receta incluida en `packaging/void-template`, o instalar las dependencias (`libX11-devel`) y compilar manualmente:
```sh
sudo xbps-install -S base-devel libX11-devel
make
sudo make install
```

### Binario directo (cualquier distribución Linux)
Descarga el binario desde [Releases](../../releases), dale permisos y muévelo a tu `$PATH`:
```sh
chmod +x rueda_color-linux-x86_64
mv rueda_color-linux-x86_64 ~/.local/bin/rueda_color
```

### Compilación manual desde el código fuente
Requiere únicamente un compilador de C (`gcc` o `clang`) y las cabeceras de X11 (`libx11-dev` en Debian/Ubuntu, `libx11` en Arch):
```sh
make
sudo make install
```

Para instalar en tu carpeta de usuario sin `sudo`:
```sh
make PREFIX=$HOME/.local install
```

---

## Uso

```sh
# Abrir rueda cromática + cuentagotas simultáneo
rueda_color

# Modo cuentagotas directo (sin abrir ventana)
rueda_color -p

# Solo imprimir el código hexadecimal sin tocar el portapapeles
rueda_color -p -n
```

### Controles en ventana

| Acción | Resultado |
| :--- | :--- |
| **Clic / arrastrar en rueda o barra** | Selecciona tono, saturación y brillo |
| **Clic / arrastrar fuera de la ventana** | Captura el color de cualquier píxel en pantalla |
| **Arrastrar fondo oscuro** | Mueve la ventana por el escritorio |
| **Doble clic / clic en muestra / `Enter`** | Copia `#RRGGBB` al portapapeles, lo imprime y sale |
| **Clic derecho / `Esc` / `q`** | Cancela y sale sin modificar el portapapeles |

## Licencia

MIT

