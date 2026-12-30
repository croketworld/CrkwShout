# Third-party software / Software de terceros

| Library | Version | Licence | Used for |
| --- | --- | --- | --- |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) | 3.8.1 | MIT | The plug-in |
| [VSTGUI](https://github.com/steinbergmedia/vstgui) | The one in the SDK | BSD | The window |
| [libshout](https://icecast.org/) | 2.4.6 | LGPL-2.0 | The connection |
| [LAME](https://lame.sourceforge.io/) | 4.1 | LGPL | MP3 |
| [libogg](https://github.com/xiph/ogg) | 1.3.6 | BSD | OGG |
| [libvorbis](https://github.com/xiph/vorbis) | 1.3.7 | BSD | OGG Vorbis |
| [doctest](https://github.com/doctest/doctest) | 2.5.3 | MIT | Tests only |

For the web, CrkwShout uses what the system already has: WinHTTP on Windows and [libcurl](https://curl.se/) on Linux. It does not include them.

The ones in the table are downloaded unchanged when building. The notices and licence texts are in the source of each one.

Para la web usa lo que ya trae el sistema: WinHTTP en Windows y [libcurl](https://curl.se/) en Linux. No los incluye.

Las de la tabla se descargan sin cambios al compilar. Los avisos y los textos de licencia están en el código de cada una.
