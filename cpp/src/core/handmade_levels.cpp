#include "core/handmade_levels.h"

namespace meshmaze {

// Seis caminos. Del centro salen pasillos en las seis direcciones. Se ve la salida al fondo de uno, pero ese
// acaba en una pared: el bueno es el que baja. Los otros cuatro llevan a los cristales o a nada.
const char* const kSixWaysDrawing = R"(mesh-maze 1
gravity: no

floor 1
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |  ^               ^|   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |  ^|   |   |   |  ^|   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+
|*  |           |   |   |   |
+   +   +---+---+---+   +---+
|   |   |   |   |   |   |   |
+   +   +---+---+---+   +---+
|    S ^     *  |E     ^    |
+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |
+---+   +---+---+---+   +---+
|   |           |   |   |   |
+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |  ^|   |   |   |  ^|   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |        *  |   |   |   |
+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+
|   |   |   |   |   |*  |   |
+---+---+---+---+---+---+---+

walls 1
BBBBBBB
BBBBBBB
BBBBBBB
BBBBBBB
BBBBBBB

walls 2
BBBBBBB
BBBBBBB
BBBBBBB
BBBBBBB
BBBBBBB

walls 3
WSSSBBB
WSSSBBB
WBMMBBB
B...BBB
B...BBB

walls 4
BBBBBBB
BBBBBBB
BTTTBBB
BBBBBBB
BBBBBBB

walls 5
BBBBBBB
BBBBBBB
BTTTBBB
BBBBBBB
BBBBBBB
)";

// El pozo. Dejarse caer es el atajo, pero cae hasta el fondo, que no tiene salida: hay que agarrarse antes, o
// subir un piso. La salida está justo debajo del fondo.
const char* const kWellDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+
|   |   |   |E  |
+---+---+---+   +
|   |  ^|   |   |
+---+   +---+   +
|   |           |
+---+---+---+---+

floor 2
+---+---+---+---+
|   |   |   |*  |
+---+---+---+   +
|*  |   |   |  ^|
+   +---+---+---+
|      ^|   |   |
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+

floor 3
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+
|   |          ^|
+---+   +---+---+
|   |   |   |   |
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+

floor 4
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+
|   |   |   |  ^|
+---+---+---+---+
|  ^|   |   |   |
+   +---+---+---+
|*  |   |   |   |
+---+---+---+---+

floor 5
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+
|      ^       ^|
+   +---+---+---+
|   |   |   |   |
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+

floor 6
+---+---+---+---+
|S              |
+---+   +---+   +
|   |   |   |   |
+---+---+---+   +
|   |   |   |   |
+---+---+---+   +
|   |   |   |*  |
+---+---+---+---+

walls 1
SSSS
SSSS
SSSS
SSSS

walls 2
MMMM
MMMM
MMMM
MMMM

walls 3
TTTT
TTTT
TTTT
TTTT

walls 4
WWWW
WWWW
WWWW
WWWW

walls 5
BBBB
BBBB
BBBB
BBBB

walls 6
SSSS
SSSS
SSSS
SSSS
)";

// El museo. Abajo, un vigilante da vueltas y hay rincones donde esperar a que pase. Arriba es la misma sala,
// pero el suyo también cruza por el medio, que es por donde se entra.
const char* const kMuseumDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 7,1,5 2,1,5 2,1,2
guard 2: route 7,2,5 7,2,2 5,2,2 4,2,4 2,2,4

floor 1
+---+---+---+---+---+---+---+---+
|   |   |   |    *  |   |   |   |
+---+---+---+   +---+---+---+---+
|   |                     1 |   |
+---+   +---+---+---+---+   +---+
|   |   |   |   |   |       |*  |
+---+   +---+---+---+   +   +   +
|   |   |   |   |   |  ^|       |
+---+   +---+---+---+---+   +---+
|                           |   |
+   +---+---+---+   +---+---+---+
|S  |   |   |   |       |   |   |
+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+
|E  |   |   |   |   |   |   |   |
+   +---+---+---+---+---+---+---+
|                           |*  |
+---+   +---+---+   +---+   +   +
|   |   |   |           |       |
+---+   +---+   +---+   +   +---+
|   |           |   |   |   |   |
+---+   +---+---+---+---+   +---+
|   | 2                     |   |
+---+---+   +---+---+---+---+---+
|   |*      |   |   |   |   |   |
+---+---+---+---+---+---+---+---+

walls 1
WWWSSWWW
WWWWWWWW
WWWWWSWS
WWWWWSWS
WWWWWWWW
WWWWSSWW

walls 2
TTTTTTTT
TTTTTTTS
TTSSSSTS
TTSSSSTT
TTTTTTTT
TSSTTTTT

objects
lamp 3,1,5 up 1
lamp 7,1,4 up 1
lamp 4,1,2 up 1
lamp 7,1,2 up 1
lamp 2,2,2 up 2
lamp 5,2,2 up 2
lamp 5,2,5 up 2
lamp 7,2,4 up 2
sconce 6,1,5 south 1
plant 1,1,5 west 1
picture 2,1,5 south 1
picture 3,1,5 north 10
vase 4,1,5 south 1
picture 5,1,5 north 19
picture 7,1,5 south 4
plant 7,1,5 east 3
picture 5,1,6 south 13
shelf 6,1,6 north 1
picture 6,1,4 west 22
vase 6,1,4 south 3
picture 7,1,3 east 7
picture 8,1,4 south 16
vase 8,1,3 north 5
picture 2,1,3 west 3
picture 2,1,2 north 20
shelf 3,1,2 north 4
picture 4,1,2 south 5
plant 4,1,1 west 5
picture 5,1,1 east 14
picture 6,1,2 north 23
vase 7,1,2 north 2
plant 6,2,5 south 2
picture 7,2,4 east 9
picture 7,2,3 west 2
picture 7,2,5 south 18
picture 5,2,5 north 11
vase 4,2,5 south 4
picture 3,2,5 north 12
picture 2,2,5 west 21
picture 3,2,6 south 6
plant 2,2,6 west 4
picture 2,2,3 east 15
picture 2,2,2 north 8
vase 1,2,2 west 6
picture 3,2,2 south 17
picture 4,2,2 north 24
picture 5,2,3 south 3
vase 6,2,3 east 1
plant 4,2,3 north 6
picture 4,2,4 east 12
picture 6,2,2 south 1
picture 7,2,2 east 5
picture 8,2,3 south 13
vase 8,2,2 north 3
)";

// La avenida. Tres calles, cada una con un vigilante que la recorre de punta a punta: se cruza por un extremo
// cuando está en el otro. Los cristales están en el extremo contrario. En la última, además, hay que andar un
// trozo por la calle, porque no se sale por donde se entra.
const char* const kAvenueDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 2,1,2
guard 2: route 10,1,4
guard 3: route 2,1,6

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|            S                              |
+   +---+---+---+---+---+---+---+---+---+   +
|                                     1  *  |
+   +---+---+---+---+---+---+---+---+---+---+
|                                           |
+   +---+---+---+---+---+---+---+---+---+   +
|*    2                                     |
+---+---+---+---+---+---+---+---+---+---+   +
|                                           |
+   +---+---+---+---+---+---+---+---+---+   +
|                                     3  *  |
+---+---+   +---+---+---+---+---+---+---+---+
|   |   |            E  |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBBBBBB
MMMMMMMMMMM
BBBBBBBBBBB
MMMMMMMMMMM
BBBBBBBBBBB
MMMMMMMMMMM
BBBBBBBBBBB
)";

// Los centinelas. No se mueven, y tapan el único paso. Hay que dejarse ver, dar la vuelta a la manzana con él
// detrás y pasar por donde estaba. El segundo está encima de la llave.
const char* const kSentriesDrawing = R"(mesh-maze 1
gravity: no
guard 1: still
guard 2: still

floor 1
+---+---+---+---+---+---+---+---+---+---+
|   |   |                       |   |   |
+---+---+   +---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+
|S          |   |   |   |   | 1        ^|
+---+---+   +---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+
|   |   |                       |   |   |
+---+---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+
|   |   |   |        *  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+
|   |   |                               |
+---+---+   +---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |*  |
+---+---+   +---+---+---+---+   +---+---+
|   |   |a2 |   |   |   |   |           |
+---+---+   +---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+
|   |   |                       |   |   |
+---+---+---+   + A +---+---+---+---+---+
|   |*          |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |E  |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM

walls 2
BBBBBBBBBB
BBBBBBBBBB
BBBBBBBBBB
BBBBBBBBBB
BBBBBBBBBB
BBBBBBBBBB
BBBBBBBBBB
)";

// El vestíbulo. Tres puertas en la sala del inicio: en el suelo, en el techo y en la pared. Cada una lleva a una
// planta que da la vuelta y vuelve a la sala con la llave siguiente. La salida está a dos pasos del inicio.
const char* const kLobbyDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 1,1,1 1,1,3 5,1,3

floor 1
+---+---+---+---+---+
|        b        1 |
+   +---+---+---+   +
|   |   |   |   |   |
+   +---+---+---+   +
|          A        |
+---+---+   +---+---+
|   |   |   |   |   |
+---+---+   +---+---+
|   |   |    *  |   |
+---+---+---+---+---+

floor 2
+---+---+---+---+---+
|*  |   |E  |   |   |
+   +---+   +---+---+
|   |   |   |   |   |
+   +---+ C +---+---+
|        S B        |
+   +---+---+---+   +
|   |   |   |   |   |
+   +---+---+---+   +
|        a          |
+---+---+---+---+---+

floor 3
+---+---+---+---+---+
|   |   |           |
+---+---+   +---+   +
|   |   |   |   |   |
+---+---+   +---+   +
|           |   |   |
+   +---+   +---+   +
|*  |   |   |   |   |
+---+---+   +---+   +
|   |   |        c  |
+---+---+---+---+---+

walls 1
SSSSS
SSSSS
SSSSS
SSBBS
SSBBS

walls 2
BTMTT
BTMTT
TTMTT
TTTTT
TTTTT

walls 3
WWWWW
WWWWW
BBWWW
BBWWW
WWWWW
)";

// El espejo. Las dos plantas son iguales. La de abajo, sin vigilantes, enseña el camino de la de arriba. La
// salida está justo encima del inicio.
const char* const kMirrorDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 5,2,3 5,2,5 3,2,5
guard 2: route 1,2,3 1,2,7 4,2,7

floor 1
+---+---+---+---+---+---+---+
|S  |*  |                   |
+   +   +   +---+---+   +   +
|   |   |   |   |       |   |
+   +   +   +---+---+---+   +
|                           |
+   +---+   +---+   +---+   +
|   |   |   |   |   |   |   |
+   +---+   +---+   +---+   +
|       |                   |
+   +   +---+   +---+   +   +
|   |   |   |   |*      |   |
+   +---+---+   +---+---+   +
|                          ^|
+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+
|E  |   |                   |
+   +   +   +---+---+   +   +
|   |   |   |   |*      |   |
+   +   +   +---+---+---+   +
|         1                 |
+   +---+   +---+   +---+   +
|   |   |   |   |   |   |   |
+   +---+   +---+   +---+   +
|       |                   |
+   +   +---+   +---+   +   +
|   |*  |   |   |       |   |
+   +---+---+   +---+---+   +
| 2                         |
+---+---+---+---+---+---+---+

walls 1
BBBBMMM
BBBBMMM
BBTTTMM
WWTTTMM
WWTTTSS
WWWWSSS
WWWWSSS

walls 2
BBBBMMM
BBBBMMM
BBTTTMM
WWTTTMM
WWTTTSS
WWWWSSS
WWWWSSS
)";

// El golpe. Un poco de todo: se baja por el pozo a por la primera llave, y su puerta abre un atajo de vuelta. La
// segunda está en otra ronda. La blanca no hace falta para salir: guarda un cristal.
const char* const kHeistDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 2,1,6 2,1,2 6,1,2
guard 2: route 6,3,7 2,3,7 2,3,3

floor 1
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |          ^        |   |
+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |
+---+   +---+---+---+   +---+
|       |   |a ^|   |   |   |
+   +   +---+   +---+   +---+
|*  |   |   |   |   |   |   |
+---+   +---+   +---+   +---+
|   |                 1 |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |  ^        |   |
+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+
|   |   |   |  ^|   |c  |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |  ^|   |   |   |
+---+---+---+---+---+---+---+
|   |                 2 |   |
+---+   +---+---+---+   +---+
|   |   |   |  A|   |   |   |
+---+   +---+   +---+   +---+
|   |           |b      |   |
+---+   +---+---+---+   +---+
|   |   |   |   |   |   |*  |
+---+   +---+---+---+   +   +
|   |                       |
+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |*  |
+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +
|            S  C           |
+   +---+---+ B +---+---+---+
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+---+
|*  |   |   |   |   |   |   |
+---+---+---+   +---+---+---+
|   |   |   |E  |   |   |   |
+---+---+---+---+---+---+---+

walls 1
SSSSSSS
SSSMSSS
SSSSSSS
SSSMSSS
SSSSSSS
SSSSSSS
SSSSSSS

walls 2
BBBBBBB
BBBMMMB
BBBBMMB
BBBMMMB
BBBBBBB
BBBBBBB
BBBBBBB

walls 3
WWWWWWW
WWWMWWW
WWWWWWW
WWWMWWW
WWWWWWW
WWWWWWW
WWWWWWW

walls 4
TTTTTTT
TTTMTTT
TTTTTTT
TTTMTTT
TTTTTTT
TTTTTTT
TTTTTTT
)";

// El apagón. La linterna brilla al fondo del primer pasillo, justo pasada la entrada. Arriba, en uno de los dos caminos,
// hay un agujero: quien no alumbra el suelo se cae a un cuartito sin puertas, donde hay un cristal.
const char* const kBlackoutDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+---+---+---+---+---+---+
| *     |   |   |           |   |
+---+   +---+---+   +---+---+---+
|   |       |   |               |
+---+---+   +---+---+   +---+   +
|                       |   |  ^|
+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |
+   +---+   +---+---+   +---+---+
|           | *^|       |   |   |
+---+---+   +---+   +---+---+---+
| S           F |             * |
+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+
|   | *         |   |   |       |
+---+---+---+   +---+---+---+   +
|   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+   +
| E                     |   |   |
+---+   +---+---+---+   +---+   +
|   |   |   |   |   |           |
+---+   +---+---+---+   +---+---+
|   |                   |   |   |
+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+

walls 1
SSSSMMMM
SSSSMMMM
SSSSMMMM
SSMMMMMM
SSMMMMMM
BBBBMMMM

walls 2
WWWWBBBB
WWWWBBBB
WWWWBBBB
WWWWBBBB
WWWWBBBB
WWWWBBBB

lights 1
xxxxxxxx
xxxxxxxx
xxxxxxx-
xxxxxxxx
xxxxxxxx
..-xxxxx

lights 2
xxxxxxxx
xxxxxxxx
.-xxxxx-
xxxxxxxx
xxxxxxxx
xxxxxxxx
)";

// Las sombras. El primer vigilante no se mueve y mira a lo largo de los dos pasillos que hay que cruzar: a oscuras y
// con la linterna apagada no ve nada. El otro va y viene por el segundo; para esperarlo hay huecos a los lados, y hay
// que meterse hasta el fondo.
const char* const kShadowsDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: route 7,1,5 2,1,5

floor 1
+---+---+---+---+---+---+---+---+---+
|         E |   |   |   |   |   |   |
+   +---+---+---+---+---+---+---+---+
|   |   |   |   | 1 |   |   |   |   |
+   +---+---+---+   +---+---+---+---+
|   |   | * |   |   |   | * |   |   |
+   +---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |
+   +---+   +---+   +---+   +---+---+
|             2                     |
+---+---+---+---+   +---+---+---+   +
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+   +
| S                               * |
+---+---+---+---+---+---+---+---+---+

walls 1
BBBMMMMMM
BBBMMMMMM
BSSMMMMMM
BSSSMMSSS
SSSSSSSSS
SSSSSSSSS
BBBBMBBBB

lights 1
...xxxxxx
.xxxxxxxx
.xxxxxxxx
.xxxxxxxx
-xxxxxxxx
xxxxxxxx-
..-xxxxx-
)";

// Las alcantarillas. Arriba, la calle está cortada, y hay que pasar por debajo. Un vigilante da vueltas por el anillo de
// abajo; la galería del medio tiene una puerta en cada punta y sirve para esperar a que pase. Todo está a oscuras menos
// debajo de los apliques, y ahí ve de lejos.
const char* const kSewersDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 2,1,2 2,1,6 8,1,6

floor 1
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|                             1    D|
+---+   +---+---+-D-+---+---+   +---+
|   |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+   +---+
|   |   D    *  |  D|*      D   |   |
+---+   +---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |   |   |
+---+   +---+---+-D-+---+---+   +---+
|  D                                |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|           |   |   |   |   |   |   |
+   +---+   +---+---+---+---+---+---+
|S  |   |   |   |   |   |   |   |   |
+   +---+---+---+---+---+---+---+   +
|   |   |   |   |    *  |   |   |   |
+   +   +---+---+   +---+---+---+   +
|   D   |   |   |   |   |           |
+   +---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |
+   +---+---+---+---+---+-D-+---+---+
|   |   |   |   |   |   |E  |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSS
BBBBBBBBB
SBSSSSSBS
SBMMSMMBS
SBSSSSSBS
BBBBBBBBB
SSSSSSSSS

walls 2
BBBBBBBBB
BWBTTTBBB
BWWTTTBBB
BWWTTTTTB
BWWTTTTTB
BBBTTTTTB
BBBBBBBBB

lights 1
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx

lights 2
---------
---------
-.-------
-.-------
---------
------.--
---------

objects
sconce 1,2,2 west 2
sconce 1,2,5 west 2
sconce 3,2,1 east 5
barrel 2,2,1 north 2
crate 3,2,2 south 3
drain 1,2,3 down 4
lamp 2,2,4 up 1
shelf 2,2,3 north 1
picture 2,2,3 east 2
plant 2,2,4 south 1
vine 5,2,3 west 2
sconce 5,2,4 south 2
plant 6,2,3 east 2
sconce 9,2,3 east 2
barrel 9,2,4 south 3
drain 8,2,4 down 5
crate 7,2,4 north 1
sconce 7,2,5 west 2
sconce 1,1,6 west 3
sconce 2,1,3 west 6
sconce 5,1,2 north 3
sconce 5,1,6 south 3
sconce 8,1,4 east 6
sconce 8,1,6 south 3
sconce 3,1,2 south 6
lamp 4,1,4 up 5
lamp 6,1,4 up 2
outlet 1,1,2 west 2
outlet 3,1,2 north 1
outlet 7,1,2 north 5
outlet 4,1,6 south 1
outlet 9,1,6 east 4
drain 6,1,2 down 2
drain 3,1,6 down 5
drain 2,1,5 down 4
barrel 9,1,6 south 2
crate 3,1,4 south 3
vine 8,1,2 north 1
)";

// La telaraña, que es lo que parece el plano: dos anillos y cuatro radios, con la araña en el centro. El anillo de fuera
// está cortado entre el inicio y la salida, así que hay que cruzar por dentro, y siempre hay otro radio por el que dar
// la vuelta. Dentro está oscuro: la linterna espanta a las pequeñas, pero la madre ve de más lejos.
const char* const kWebDrawing = R"(mesh-maze 1
gravity: yes
spider 1: random

floor 1
+---+---+---+---+---+---+---+---+---+
| S                               * |
+   +---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+   +---+---+---+   +---+---+---+   +
|   |   |                   |   |   |
+   +---+   +---+   +---+   +---+   +
|   |   |   |   |   |   |   |   |   |
+   +---+   +---+   +---+   +---+   +
|                 *1                |
+   +---+   +---+   +---+   +---+   +
|   |   |   |   |   |   |   |   |   |
+   +---+   +---+   +---+   +---+   +
|   |   |                   |   |   |
+   +---+---+---+   +---+---+---+   +
|   |   |   |   |   |   |   |   |   |
+   +---+---+---+   +---+---+---+   +
| * |                             E |
+---+---+---+---+---+---+---+---+---+

walls 1
TTTTTTTTT
TSSSSSSST
TSSSSSSST
TSSWWWSST
TSSWWWSST
TSSWWWSST
TSSSSSSST
TSSSSSSST
TTTTTTTTT

lights 1
.........
.-------.
.-xxxxx-.
.-xxxxx-.
.-xxxxx-.
.-xxxxx-.
.-xxxxx-.
.-------.
.........
)";

} // namespace meshmaze
