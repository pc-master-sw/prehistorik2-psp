# Prehistorik 2 para PSP

Adaptación nativa de Prehistorik 2 (1993) para PlayStation Portable. Usa el motor C de Grégory Montoir y se compila para Allegrex con PSPSDK. La pantalla de juego usa 480 × 272, el Graphics Engine dibuja los sprites y el mezclador reproduce la música y los efectos de la edición DOS.

La presentación de TITUS y el menú ocupan la pantalla completa y conservan las proporciones del arte. La adaptación corrige el parpadeo de GAME OVER y un bloqueo al salir de la caverna en el nivel 1.

Durante la partida, **R** alterna entre la vista amplia y el zoom DOS. El zoom muestra un encuadre de 320 × 200 que sigue al personaje, con el HUD completo y márgenes laterales para conservar la proporción. El juego arranca en vista amplia.

## Compilar el EBOOT

Necesitás Git, Bash, Python 3, Make y [PSPDEV con PSPSDK](https://github.com/pspdev/pspdev), incluido `libmodplug` para PSP. En Windows podés compilar desde WSL2 con el toolchain instalado allí.

```bash
git clone https://github.com/pc-master-sw/prehistorik2-psp.git
cd prehistorik2-psp
bash scripts/build.sh
```

Si tu toolchain está fuera del `PATH`, indicá su directorio con la variable `PSPDEV`. El script descarga la revisión del motor fijada en `engine.lock` y aplica los cambios en un directorio de compilación local. La línea `BUILD_OUTPUT` indica dónde quedaron `EBOOT.PBP` y su suma SHA-256.

## Instalar en la PSP

1. Creá `PSP/GAME/PREHISTORIK2/` en la Memory Stick.
2. Copiá allí el `EBOOT.PBP` que compilaste.
3. Copiá los archivos `.SQZ` y `.TRK` de tu edición DOS a `PSP/GAME/PREHISTORIK2/Game/`.
4. Abrí **Prehistorik 2** desde **Juego → Memory Stick** en una PSP que pueda ejecutar homebrew.

Usá un conjunto de archivos DOS de una sola edición por instalación. La demo se reconoce por `JOYSTICK.SQZ`. Para conservar otra instalación, usá una carpeta distinta dentro de `PSP/GAME`.

## Controles

| Mando PSP | Acción |
| --- | --- |
| Cruceta o stick | Moverse |
| Abajo | Activar una puerta cuando el personaje está en posición |
| Círculo | Saltar |
| Cuadrado | Garrote durante el juego, avanzar en la intro o cerrar GAME OVER |
| R | Alternar entre la vista amplia y el zoom DOS |
| Start | Comenzar desde el menú |
| Start + Select | Salir al menú de la PSP |
| HOME y confirmar | Salir desde el diálogo del sistema |

## Estado de las pruebas

La salida de la primera caverna se verificó en PSP física con una compilación anterior. En PPSSPP 1.20.4 se comprobó el cambio de zoom con R, el HUD completo, la salida de la caverna con el zoom activo y el regreso al menú desde GAME OVER. El selector de zoom queda pendiente de validar en PSP física.

## Créditos

Prehistorik 2 es un juego de Titus Interactive. El motor C es de Grégory Montoir. El repositorio publica la adaptación y la receta de compilación, con el motor obtenido en forma separada. La revisión de `cyxx/blues` utilizada no declara una licencia de redistribución. Los archivos DOS se aportan por separado para la instalación. [Motor cyxx/blues](https://github.com/cyxx/blues) · [Referencia técnica pre2_port](https://github.com/missingno7/pre2_port)
