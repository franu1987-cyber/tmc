# Bosque Picori

**The Legend of Zelda: The Minish Cap en tu teléfono Android, con doble pantalla en una sola y menús en español.**

Bosque Picori es un proyecto de aficionados, gratuito y de código abierto. Está hecho sobre [Project Picori](https://github.com/999sian/tmc) y la versión de doble pantalla de [samyost1/tmc-android](https://github.com/samyost1/tmc-android).

> **No incluye el juego.** Necesitas tu propia copia de Minish Cap en formato `.gba`. No pidas ni subas ROMs aquí.

<img src="docs/bosque-picori.png" width="300" alt="Vista previa: el juego arriba, el panel de objetos en medio y la cruceta con los botones abajo">

*Vista previa hecha sin ROM: en el teléfono, el juego y los iconos del panel salen de tu propia copia.*

## Qué tiene

- **Doble pantalla en un solo teléfono.** El juego va arriba, el panel en medio y los controles abajo. Los corazones, los objetos y las rupias se ven en el panel, y la pantalla de arriba queda limpia.
- **Panel táctil.** Mapa, misión, objetos y ajustes. Toca un objeto para ponerlo en A o mantenlo pulsado para ponerlo en B.
- **Botón GUARDAR.** Guarda tu partida sin abrir el menú de pausa.
- **Cruceta fija de estilo portátil**, o joystick si lo prefieres.
- **Menús en español.** Algunos nombres técnicos siguen en inglés.
- **Gráficos HD opcionales.** Suavizan los dibujos y las letras originales.
- **Sonido ajustable** para parlante, audífonos o la mezcla original.
- **Autoguardado** mientras juegas y al salir de la app.

En dispositivos con dos pantallas, como la AYN Thor, el panel sale en la segunda pantalla.

## Qué ROM usar

| ROM | Menús de la app | Historia y diálogos |
|---|---|---|
| Europea | Español | Español, inglés, francés, alemán o italiano |
| USA | Español | Solo inglés |

La app reconoce la ROM por su contenido, así que el nombre del archivo no importa.

## Cómo instalarlo

**[Descargar la última versión](https://github.com/franu1987-cyber/tmc/releases/latest)**. No hace falta tener cuenta en GitHub.

1. En **Assets**, descarga el archivo `Bosque-Picori-....apk`.
2. Ábrelo para instalarlo. Android puede avisar de que el desarrollador es desconocido.
3. Abre la app, toca **Elegir ROM...** y selecciona tu archivo `.gba`. La primera vez tarda alrededor de un minuto.

**Al actualizar**, instala el APK nuevo encima del anterior para conservar la partida. Si desinstalas la app, la partida se borra.

**Sobre la seguridad:** la clave que firma los APK está en este repositorio público. Permite actualizar sin perder la partida, pero no demuestra quién hizo un APK. Instala solo los que descargues de [Releases](https://github.com/franu1987-cyber/tmc/releases) en este repositorio.

## Problemas conocidos

- El proyecto está en pruebas y puede tener fallos.
- El menú de pausa del propio juego no es táctil; usa la cruceta y los botones.
- **GUARDAR** no funciona durante escenas, diálogos o con la pausa abierta. Al cargar, continúas desde la última sala a la que entraste.
- Los gráficos HD pueden ir más lentos en teléfonos modestos. Se apagan en Ajustes.

Si encuentras un fallo, incluye el modelo de tu teléfono, la región de tu ROM y una captura.

## Compilarlo

En tu copia del repositorio, abre **Actions → CI Build → Run workflow**, elige la rama `bosque-picori` y la plataforma `android`.

Para publicar una versión, actualiza `docs/NOVEDADES.md`, abre **Actions → Publicar Bosque Picori → Run workflow**, elige la rama `bosque-picori` y escribe el número. GitHub compila el APK y lo pone en Releases.

Para compilar en tu computadora necesitas el SDK de Android, el NDK r26 y [xmake](https://xmake.io):

```sh
git submodule update --init --recursive
for abi in arm64-v8a x86_64; do
  xmake f -y -p android -a $abi --ndk=$ANDROID_NDK_HOME \
      --game_version=USA --widescreen_width=384
  xmake build -y tmc_pc
done
cd android && ./gradlew assembleRelease
```

El APK queda en `android/app/build/outputs/apk/release/`.

## Créditos

Este proyecto existe gracias al trabajo de otras personas:

- [Project Picori](https://github.com/999sian/tmc), de 999sian y colaboradores: el port nativo del juego.
- [samyost1/tmc-android](https://github.com/samyost1/tmc-android): el panel de la segunda pantalla.
- [Raekwon1603/tmc-android](https://github.com/Raekwon1603/tmc-android): la base para Android y la segunda pantalla.
- [zeldaret/tmc](https://github.com/zeldaret/tmc): la descompilación en la que se apoya todo.

Los cambios de Bosque Picori se hicieron con ayuda de Claude, una inteligencia artificial de Anthropic.

## Licencia y aviso

El código se distribuye bajo GPL-3.0; consulta [`LICENSE`](LICENSE). Los componentes de terceros conservan sus licencias, indicadas en [`THIRD-PARTY-LICENSES.md`](THIRD-PARTY-LICENSES.md).

Bosque Picori no es un producto oficial y no está afiliado a Nintendo ni respaldado por ella. The Legend of Zelda y The Minish Cap son propiedad de Nintendo.
