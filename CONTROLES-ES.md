# Controles de teclado y ratón — Downhill Revived (build personalizada)

Esta versión añade un menú completo de controles, **dirección con ratón**, un **preset WASD**
pensado para jugar sin complicaciones y **textos en español**.

El idioma se cambia en `OPTIONS` → `PC SETTINGS` → `JUEGO` → `IDIOMA`. La primera vez, si no hay idioma
guardado, el juego usa el idioma del sistema (español en un escritorio en español). El español está en
`lang/es.txt`; para completar o corregir textos basta editar ese archivo (no hay que recompilar).
La plantilla con todas las cadenas está en `lang/template.txt` y la guía en
`docs/TRANSLATING.md`. La traducción incluida cubre menús, HUD, trucos y avisos; las biografías
y tutoriales largos que falten se pueden añadir en `lang/es.txt` sin recompilar.

## Ajustes del PC

`OPTIONS` → `PC SETTINGS` tiene pestañas:

- `DISPLAY` / `GRAPHICS`: resolución, ventana, forma de imagen, escalado, texturas, fuente y V-Sync.
- `CONTROLS`: la pantalla de rebinding de teclado y mandos, y la fila **RATÓN** para la dirección
  con ratón, sensibilidad, retorno al centro, inclinación y botones.
- `ONLINE`: las opciones de las salas.
- `GAME`: películas, vibración, zona muerta, iconos, FPS, desbloqueo, nombres e **IDIOMA**.
- En `GRÁFICOS` está la fila **EFECTOS** con el desenfoque, la zona nítida, la nitidez, el brillo, el antialiasing, el color, la viñeta, los rayos de sol y el debanding.

El teclado ya viene configurado con el layout WASD + ratón que tenías asignado; se puede cambiar
en `CONTROLS` (teclado, mando 1 o mando 2). Los botones del ratón siguen siendo izquierdo = Cross,
derecho = Triangle y central = R3 mientras se conduce.

## Desenfoque y efectos de imagen

En `OPCIONES` → `REVIVED SETTINGS` → `GRÁFICOS` → `EFECTOS` están todos los efectos, opcionales:

| Ajuste | Rango | Qué hace |
|---|---|---|
| `DESENFOQUE DE MOVIMIENTO` | 0–200 % | Desenfoque radial por velocidad (140 % por defecto). |
| `ZONA NÍTIDA` | 50–150 % | Tamaño del centro que queda limpio. |
| `NITIDEZ` | 0–100 % | Realce de bordes; 0 = desactivado. |
| `BLOOM` | 0–100 % | Resplandor sobre sol, chispas, luces y sangre (30 % por defecto). |
| `SUAVIZADO DE BORDES` | Off / Bajo / Alto | FXAA para vallas, árboles, chispas y textos (Alto por defecto). |
| `COLOR` | Natural / Vívido / Cine | Corrección de color por preset. |
| `SATURACIÓN` | 50–150 % | Saturación del color. |
| `CONTRASTE` | 50–150 % | Contraste del color. |
| `VIÑETA` | 0–100 % | Oscurece las esquinas; crece con la velocidad y respeta el HUD (35 % por defecto). |
| `RAYOS DE SOL` | Off / Bajo / Alto | Rayos de luz desde el sol cuando está en pantalla (Bajo por defecto). |
| `ANTIBANDAS` | Off / On | Dithering para quitar bandas en cielos y sombras (On por defecto). |
| `DINÁMICO` | Off / On | Saturación y contraste también crecen con la velocidad (On por defecto); Off los deja estáticos. |
| `CLIMA` | Off / On | Lluvia o nieve en pantalla cuando el circuito tiene clima activo (On por defecto). |

El desenfoque, la viñeta y, con `DINÁMICO`, la saturación y el contraste dependen de la velocidad
real de la bici: girar la cámara con las teclas de dirección no los cambia. El piloto, el HUD, los
menús y la pausa se mantienen nítidos. La nitidez, el color y el bloom también se aplican en menús.
La línea de ayuda bajo la lista explica el efecto seleccionado.

## Preset WASD + ratón (el que está activo)

| Tecla / entrada | Acción |
|---|---|
| `W` o clic izquierdo | Acelerar (Cross; dos toques = sprint) |
| `S` | Frenar (Triangle; en el aire, ajustar truco) |
| `A` / `D` | Girar a izquierda / derecha |
| Flechas | Girar e inclinar (alternativa; arriba/abajo inclinan) |
| `Q` | Truco L1 |
| `E` | Truco R1 |
| `Shift` | Truco L2 |
| `Espacio` | Truco R2; bunny hop / salto impulsado |
| `Q` + `E` | **Superman** (L1+R1), la acrobacia fácil |
| `F` | libre (ya no hace truco) |
| `X` / `C` | Puñetazo / patada |
| `B` | Derrapaje (L3) |
| `V` | Sprint (R3) |
| `Tab` | Cámara (mantén y usa arriba/abajo); dos toques = bail out |
| `Enter` | Pausa / empezar carrera |
| `Esc` | Atrás en menús; pausa en carrera |
| Ratón | Girar (con `Mouse steering` activado) |
| Clic izquierdo | Acelerar |
| Clic derecho | Frenar |
| Botón central | Sprint |

Para las acrobacias: mantén `Q`, `E`, `Shift` o `Espacio` en el aire. Las combinaciones de esas cuatro
teclas producen los trucos; **`Q`+`E` es Superman**. También puedes combinarlas con las flechas
para las variantes que piden dirección.

## Cambiar el preset o las teclas

`OPTIONS` → `PC SETTINGS` → `Controls: Keyboard & Mouse`:

- **Preset: WASD + mouse**: vuelve a poner este reparto.
- **Preset: classic arrows**: el reparto original (flechas, Espacio/X, A/D trucos, etc.).
- **Keyboard bindings**: cambia cualquier acción, dos teclas + un botón de ratón por acción.
- **Mouse settings**: dirección con ratón, sensibilidad, retorno al centro, inclinación y botones.
- **Reset bindings to the defaults**: vuelve al reparto clásico.

Al pulsar Cross sobre una tecla entra en modo captura: pulsas la tecla o el botón y queda
asignado. `Esc` cancela; `Supr` borra esa tecla. Todo se guarda al instante en `dhd.ini`.

## Ratón

Con `Mouse steering` activado, el puntero se captura solo mientras vas en bici. Mueve el ratón
para girar y el manillar vuelve al centro al parar. Ajustes recomendados:

- `Sensitivity`: `5` (súbelo si tienes que mover mucho el ratón, bájalo si te pasas).
- `Return to centre`: `NORMAL` o `FAST`.
- `Mouse lean`: `OFF` al principio.
- `Mouse buttons`: `ON`.

## dhd.ini

El preset WASD queda guardado así:

```ini
DHD_CONTROLS = left=A+LEFT;right=D+RIGHT;up=UP;down=DOWN;cross=W+MOUSE1;triangle=S+BACKSPACE+MOUSE2;square=X;circle=C;l1=Q;r1=E;l2=R;r2=SPACE;l3=B;r3=V+MOUSE3;select=TAB;start=ENTER
DHD_MOUSE_STEER = 1
DHD_MOUSE_SENS = 5
DHD_MOUSE_RECENTER = normal
DHD_MOUSE_LEAN = 0
DHD_MOUSE_BUTTONS = 1
```

Las teclas se guardan por su posición física (como el teclado original), así que en AZERTY/QWERTZ
se usan las mismas teclas que en QWERTY.

## Actualizaciones y copia de seguridad

- `auto_update = off` está puesto para que una actualización oficial no sustituya este `dhd`.
  No aceptes una actualización desde el launcher si quieres conservar el menú nuevo.
- El código y la compilación están en `/home/abstem/Documents/DEV/downhill-revived-0.7.7`.


## Iconos de botones (Xbox/PlayStation/Nintendo)

La 0.7.7 ya trae iconos reales:

- `OPTIONS` → `PC SETTINGS` → **ICONOS** (`Prompts`): Auto, PlayStation, Xbox o Nintendo.
- `OPTIONS` → `PC SETTINGS` → `Controles` → **ETIQUETAS DE BOTONES**: `ICONOS` (los iconos del juego) o `TECLADO` (W, S, SHIFT...).

Con Xbox, los iconos son A/B/X/Y, LB/RB, LT/RT; con teclado, las teclas asignadas.

## Lista de trucos en la pausa

En partida, `PAUSA` → `LISTA DE TRUCOS` abre una página con:

- **TRUCOS BÁSICOS**: One Hander, Saran Wrap, One Legger, Table Top, Superman, Nac Nac, Bar Kneel,
  Candy Bar, Can Can, Cliff Hanger, Scissors, Switchblade, Indian Air y McMetz.
- **TRUCOS AVANZADOS**: los que se hacen con Triángulo + botones (No Footer, Barney, No Hander,
  Heel Clicker, Double Can Can, Bar Hop, Spread Eagle, Toboggan, Cordova, Look Down, Hart Attack,
  Whipped Cat Nac, Lazy Boy y Air Walk).
- **MOVIMIENTOS ESPECIALES**: Signature, Stoppie, Manual, Grind, giros y volteretas.

Los botones se muestran según el dispositivo: teclas del teclado, LB/RB/LT/RT en Xbox,
L1/R1/L2/R2 en PlayStation o L/R/ZL/ZR en Nintendo. Añade Triángulo para el SuperStyle en los
trucos básicos.
