<h1 align="center">CrkwShout</h1>

<p align="center"><b><a href="#es">Español</a> · <a href="#en">English</a></b></p>

---

<a id="es"></a>

## Español

CrkwShout es un plugin VST® 3 que emite por internet el sonido de tu programa de audio. Lo envía directamente a un servidor Icecast o SHOUTcast, o a una radio web que lo admita, sin grabar la salida del equipo con otro programa.

![Ventana de CrkwShout durante una emisión](docs/images/directo-es.png)

> [!NOTE]
> CrkwShout es una aplicación nueva, hecha desde cero para VST 3. Se inspira en [ShoutVST](https://github.com/Iunusov/ShoutVST), un plugin antiguo: hace lo que hacía aquel y añade más, con tecnología actual y más segura.

> [!WARNING]
> En desarrollo. Se ha probado en Linux con Ardour 8.4 y con un servidor Icecast 2.4.4. Falta probarlo en otros programas de audio y con servidores SHOUTcast y RoarAudio de verdad.

[Funciones](#es-funciones) · [Compilar](#es-compilar) · [Uso](#es-uso) · [Límites](#es-limites) · [Pruebas](#es-pruebas) · [Licencia](#es-licencia)

<a id="es-funciones"></a>

### Funciones

- **MP3 u OGG Vorbis**, con la calidad y la frecuencia que elijas.
- **Icecast**, Icecast 1.x, **SHOUTcast** y RoarAudio.
- **Por la web**, a una radio web que lo admita: sin abrir puertos y con la conexión cifrada.
- **Datos de la emisión:** nombre, web, género, artista, título y descripción.
- **Título en directo:** cambia lo que suena sin cortar la emisión.
- **Reconexión automática**, si la activas: tras un corte vuelve a conectar sola.
- **No frena tu proyecto:** el sonido no espera a la red ni al codificador.
- **Explica los fallos:** si no conecta o se corta, dice por qué.
- **Los ajustes se guardan con el proyecto**, menos la contraseña.
- **Español e inglés**, según el idioma del equipo.

<a id="es-compilar"></a>

### Compilar

Todavía no hay descargas. CMake baja las dependencias en una versión fija.

#### Windows

Necesitas [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) 3.25 o posterior y [Visual Studio](https://visualstudio.microsoft.com/) con las herramientas de C++.

```powershell
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -A x64
cmake --build build --config Release --target crkwshout
```

El plugin queda en `build\VST3\Release\CrkwShout.vst3`. Para instalarlo, copia esa carpeta entera en `C:\Program Files\Common Files\VST3` y vuelve a buscar plugins en tu programa de audio.

#### Linux

En Ubuntu 24.04:

```bash
sudo apt install build-essential git cmake pkg-config libwayland-dev wayland-protocols \
  libx11-dev libfreetype-dev libxcb1-dev libxcb-util-dev libxcb-cursor-dev libxcb-keysyms1-dev \
  libxcb-xkb-dev libxkbcommon-dev libxkbcommon-x11-dev libglib2.0-dev libcairo2-dev \
  libpango1.0-dev libfontconfig1-dev libgtkmm-3.0-dev libcurl4-openssl-dev
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target crkwshout
```

El plugin queda en `build/VST3/Release/CrkwShout.vst3`. Para instalarlo, copia esa carpeta entera en `~/.vst3`.

<a id="es-uso"></a>

### Uso

1. Añade CrkwShout como efecto en la pista principal.
2. Escribe el servidor, el puerto, el usuario, la contraseña y el punto de montaje. Por la web bastan la dirección y la contraseña.
3. Elige el formato, la frecuencia y la calidad.
4. Pulsa **Conectar**. Cuando aparezca **En directo**, estás emitiendo.

El [manual de usuario](docs/manual/es.md) explica cada campo y cada aviso.

<a id="es-limites"></a>

### Límites

- Solo va cifrada la conexión por la web, con una dirección `https://`. En las demás la contraseña viaja sin proteger: úsala en una red de confianza y no la repitas en otros sitios.
- Lo que suena mientras no hay conexión no se emite después.
- La emisión pide aparecer en los directorios públicos del servidor.
- En MP3, Icecast 2.4 muestra mal los acentos del nombre y de la descripción, salvo que su configuración ponga `<charset>UTF-8</charset>` en ese punto de montaje. El título sale bien.
- Hay que escribir la contraseña cada vez que abres el proyecto.
- Por la web solo va MP3, como mucho a 192 kbit/s y 44100 Hz. En Linux hace falta la biblioteca libcurl del sistema.
- En Linux se ha probado en Ardour 8.4, con X11. Al cerrar su ventana se pierde el texto copiado en ella.

<a id="es-pruebas"></a>

### Pruebas

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Usan un servidor simulado en el propio equipo y no reproducen sonido. También pasan el validador oficial de VST 3. Las pruebas de la ventana solo se ejecutan con `CRKWSHOUT_DISPOSABLE_WINDOWS=1`, porque abren ventanas y mueven el foco.

<a id="es-licencia"></a>

### Créditos y licencia

- CrkwShout: [CroketWorld](https://croket.tech).
- Inspiración: ShoutVST, de [Iunusov](https://github.com/Iunusov/ShoutVST) y [Gargaj](https://github.com/Gargaj/ShoutVST).

Se distribuye con licencia [MIT](LICENSE): es gratuito y puedes usarlo, cambiarlo e incluirlo en tus programas. Las bibliotecas que usa están en [THIRD-PARTY.md](THIRD-PARTY.md). VST es una marca registrada de Steinberg Media Technologies GmbH.

[Informar de un problema](https://github.com/croketworld/CrkwShout/issues/new)

---

<a id="en"></a>

## English

CrkwShout is a VST® 3 plug-in that streams the sound of your audio software over the internet. It sends it straight to an Icecast or SHOUTcast server, or to a web radio that accepts it, with no other program to capture the computer's output.

![CrkwShout's window during a broadcast](docs/images/directo-en.png)

> [!NOTE]
> CrkwShout is a new application, written from scratch for VST 3. It takes inspiration from [ShoutVST](https://github.com/Iunusov/ShoutVST), an old plug-in: it does what that one did and adds more, with current and safer technology.

> [!WARNING]
> In development. It has been tested on Linux with Ardour 8.4 and with an Icecast 2.4.4 server. It still has to be tested in other audio software and with real SHOUTcast and RoarAudio servers.

[Features](#en-features) · [Building](#en-building) · [Use](#en-use) · [Limits](#en-limits) · [Tests](#en-tests) · [Licence](#en-licence)

<a id="en-features"></a>

### Features

- **MP3 or OGG Vorbis**, at the bitrate and sample rate you choose.
- **Icecast**, Icecast 1.x, **SHOUTcast** and RoarAudio.
- **Through the web**, to a web radio that accepts it: with no ports to open and an encrypted connection.
- **Stream details:** name, website, genre, artist, title and description.
- **Live title:** change what is playing without stopping the broadcast.
- **Automatic reconnection**, if you turn it on: after a cut it connects again by itself.
- **Does not hold up your project:** the audio never waits for the network or the encoder.
- **Explains what went wrong** if it cannot connect or the connection is lost.
- **Settings are saved with the project**, except the password.
- **Spanish and English**, depending on the computer's language.

<a id="en-building"></a>

### Building

There are no downloads yet. CMake fetches the dependencies at a fixed version.

#### Windows

You need [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) 3.25 or later and [Visual Studio](https://visualstudio.microsoft.com/) with the C++ tools.

```powershell
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -A x64
cmake --build build --config Release --target crkwshout
```

The plug-in is written to `build\VST3\Release\CrkwShout.vst3`. To install it, copy that whole folder to `C:\Program Files\Common Files\VST3` and scan for plug-ins again in your audio software.

#### Linux

On Ubuntu 24.04:

```bash
sudo apt install build-essential git cmake pkg-config libwayland-dev wayland-protocols \
  libx11-dev libfreetype-dev libxcb1-dev libxcb-util-dev libxcb-cursor-dev libxcb-keysyms1-dev \
  libxcb-xkb-dev libxkbcommon-dev libxkbcommon-x11-dev libglib2.0-dev libcairo2-dev \
  libpango1.0-dev libfontconfig1-dev libgtkmm-3.0-dev libcurl4-openssl-dev
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target crkwshout
```

The plug-in is written to `build/VST3/Release/CrkwShout.vst3`. To install it, copy that whole folder to `~/.vst3`.

<a id="en-use"></a>

### Use

1. Add CrkwShout as an effect on the master track.
2. Enter the server, port, user name, password and mount point. Through the web, the address and the password are enough.
3. Choose the format, sample rate and bitrate.
4. Click **Connect**. When you see **Live**, you are on air.

The [user manual](docs/manual/en.md) explains every field and every message.

<a id="en-limits"></a>

### Limits

- Only the connection through the web is encrypted, with an `https://` address. In the others the password travels unprotected: use it on a network you trust and do not reuse that password elsewhere.
- Whatever plays while there is no connection is not broadcast later.
- The broadcast asks to be listed in the server's public directories.
- In MP3, Icecast 2.4 shows the accents of the name and the description wrongly, unless its configuration has `<charset>UTF-8</charset>` for that mount point. The title is right.
- You have to enter the password each time you open the project.
- Through the web it only sends MP3, at 192 kbit/s and 44100 Hz at most. On Linux it needs the libcurl library of the system.
- On Linux it has been tested in Ardour 8.4, with X11. Text copied from its window is lost when the window closes.

<a id="en-tests"></a>

### Tests

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

They use a simulated server on the same computer and play no sound. They also run the official VST 3 validator. The window tests only run with `CRKWSHOUT_DISPOSABLE_WINDOWS=1`, because they open windows and take the focus.

<a id="en-licence"></a>

### Credits and licence

- CrkwShout: [CroketWorld](https://croket.tech).
- Inspiration: ShoutVST, by [Iunusov](https://github.com/Iunusov/ShoutVST) and [Gargaj](https://github.com/Gargaj/ShoutVST).

Distributed under the [MIT](LICENSE) licence: it is free, and you can use it, change it and include it in your own programs. The libraries it uses are listed in [THIRD-PARTY.md](THIRD-PARTY.md). VST is a registered trademark of Steinberg Media Technologies GmbH.

[Report a problem](https://github.com/croketworld/CrkwShout/issues/new)
