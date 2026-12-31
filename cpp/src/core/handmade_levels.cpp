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
clever: yes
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
clever: yes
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

// La mansión. El vigilante da vueltas: por el pasillo hacia un lado y por las habitaciones, que se comunican, hacia el
// otro. Se le puede seguir a distancia o ir por dentro de las paredes: la primera puerta secreta está enfrente del
// inicio, y da a un pasadizo que lleva al otro lado y a un cuarto escondido de la planta de arriba. En la biblioteca hay
// otra, que solo guarda un cristal. El salón es de dos plantas, y el pasillo de arriba le da la vuelta.
const char* const kManorDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 2,1,1 2,1,3 8,1,3 8,1,1

floor 1
+---+---+---+---+---+---+---+---+---+
|       ?*  |     1     |           |
+   +   +---+   +   +   +   +   +   +
|           D           D           |
+---+-D-+---+---+-D-+---+---+-D-+---+
|                                   |
+   +---+---+---+---+---+---+---+   +
|S      ?          ^        ?       |
+   +   +---+---+---+---+---+---+   +
|       |               D           |
+   +   +   +   +   +   +   +---+   +
|       |*              |      ^|   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|   |           |   |           |   |
+---+   +   +   +---+   +   +   +---+
|   |           |   |        *  |   |
+---+---+-D-+---+---+---+-D-+---+---+
|                                   |
+   +---+---+---+-?-+---+---+---+   +
|   |   |   |*          |   |   |   |
+   +---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |
+   +---+---+---+---+---+---+---+   +
|E  |   |   |   |   |   |   |       |
+---+---+---+---+---+---+---+---+---+

walls 1
WWSTTTBBB
WWWTTTBBB
WWWWWWWWW
TTSSSSSBB
TTTTTTBBB
TTTTTTBBB

walls 2
WWWWBBBBB
WWWWBBBBB
WWWWWWWWW
WSSSSSSSB
WWWWWWWBB
WWWWWWWBB

vaults 1
bbbbbbbbb
bbbbbbbbb
aaaaaaaaa
b..b.b..b
b.......b
b.......b

vaults 2
.bbb.bbb.
.bbb.bbb.
bbbbbbbbb
bbbbbbbbb
bbbbbbbbb
bbbbbbbbb

lights 1
..-......
.........
.........
..xxxxx..
.........
.........

lights 2
.........
.........
.........
...---...
.........
.........

ceiling 2
.........
.........
hhhhhhhhh
hhhhhhhhh
hhhhhhhhh
hhhhhhhhh

stairs 1
.........
.........
.........
.........
.........
.......>.

objects
shelf 1,1,1 north 1
shelf 2,1,1 north 3
shelf 1,1,1 west 2
shelf 1,1,2 west 5
picture 3,1,2 south 3
lamp 2,1,2 up 1
vase 3,1,1 east 2
picture 5,1,1 north 8
plant 4,1,1 west 1
plant 6,1,1 east 4
lamp 5,1,2 up 2
sconce 4,1,2 south 1
crate 7,1,1 north 2
crate 8,1,1 north 5
barrel 9,1,1 east 1
sconce 9,1,1 north 3
picture 2,1,3 south 1
picture 5,1,3 south 5
picture 8,1,3 south 9
sconce 1,1,3 west 1
sconce 4,1,3 north 1
sconce 7,1,3 north 1
sconce 9,1,3 east 1
plant 1,1,4 west 2
lamp 1,1,5 up 2
picture 1,1,5 west 12
vase 2,1,6 south 1
plant 1,1,6 south 3
barrel 3,1,4 south 4
vine 4,1,4 north 1
crate 6,1,4 south 6
vine 7,1,4 north 3
picture 4,1,5 north 6
shelf 5,1,6 south 4
plant 3,1,5 west 5
barrel 6,1,6 south 2
barrel 7,1,6 south 5
sconce 9,1,5 east 3
sconce 7,1,5 north 3
drain 7,1,5 down 1
lamp 2,2,1 up 2
shelf 2,2,1 north 2
shelf 3,2,1 north 6
picture 4,2,1 north 10
plant 2,2,2 west 6
picture 7,2,1 north 4
lamp 7,2,2 up 3
vase 6,2,1 west 5
shelf 8,2,1 east 1
sconce 1,2,3 west 1
picture 2,2,3 north 7
picture 5,2,3 north 2
picture 8,2,3 north 11
plant 4,2,3 south 1
plant 6,2,3 south 3
crate 6,2,4 east 1
crate 4,2,4 south 3
vase 6,2,4 south 3
lamp 5,2,4 up 6
picture 9,2,4 east 14
barrel 9,2,6 south 3
sconce 1,2,5 west 1
vase 1,2,6 south 4
lamp 5,2,5 up 1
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
|                 *1              K |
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

// El cuartel. Los tres duermen en las esquinas de un dormitorio a oscuras, y la llave está en medio: se llega sin que se
// enteren pasando a dos celdas de cada uno. O se los hace salir con un tiro en la otra punta.
const char* const kBarracksDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: still
guard 3: still

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|                                           |
+   +   +---+-D-+---+---+---+---+---+-D-+   +
|   |     * |                   |       |   |
+   +   +   +---+---+-D-+---+---+   +   +   +
|   |       |  1               2| G   ! |   |
+   +---+---+   +   +   +   +   +---+---+ A +
| S       P |         a         | E         |
+   +---+---+   +   +   +   +   +---+---+---+
|   | !     |         *        3| *   ! |   |
+   +   +   +---+-D-+---+---+---+   +   +   +
|   |       |                   |       |   |
+   +---+   +---+---+---+---+-D-+---+   +   +
|                                           |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMMM
MSSTTTTTBBM
MSSWWWWWBBM
MBBWWWWWBBM
MSSWWWWWSSM
MSSTTTTTSSM
MMMMMMMMMMM

lights 1
...........
...-----...
...xxxxx...
...xxxxx...
...xxxxx...
...-----...
...........
)";

// El mirador. Desde el principio se ve la salida, detrás de dos ventanas, pero se entra por el otro lado. La galería tiene
// ventanas a los dos lados: por las de dentro se vigila la ronda, y también es por donde él descubre al jugador.
const char* const kLookoutDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 3,1,3 7,1,3 7,1,5 3,1,5

floor 1
+---+-=-+---+-=-+---+-=-+---+-=-+---+
|                 S                 |
+   +---+-:-+---+-:-+---+-:-+---+   +
=   | *                         |   =
+   +   +   +---+   +---+   +   +   +
|   :     1                     :   |
+   +   +   +   +-:-+   +   +   +   +
= ! |           | E |           | P =
+   +   +   +   +   +   +   +   +   +
|   :                           :   |
+   +   +   +---+   +---+   +   +   +
=   |                         * |   =
+   +---+-:-+---+   +---+-:-+---+   +
| *                                 |
+---+-=-+---+-=-+---+-=-+---+-=-+---+

walls 1
WWWWWWWWW
WSSSSSSSW
WSSSSSSSW
WSSSTSSSW
WSSSSSSSW
WSSSSSSSW
WWWWWWWWW
)";

// El polvorín. Al fondo del pasillo a oscuras duerme un vigilante, con un barril delante y una pared agrietada detrás: de
// un tiro cae él y se abre el atajo. Sin disparar también se llega, por el norte, detrás del que da vueltas a la manzana.
// En la calle del sur hay otro cristal tras otra pared, y ahí un barril hace explotar al otro.
const char* const kPowderDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: route 8,1,5 7,1,6
guard 3: route 4,1,1 8,1,1 8,1,3 4,1,3

floor 1
+---+---+---+---+---+---+---+---+---+---+
| !                    3        |   | * |
+   +---+---+   +---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |
+   +---+---+   +---+---+---+   +---+   +
|   |   |   |         O                 |
+   +---+---+---+---+---+---+---+---+   +
|             O    1%     K   *       E |
+   +---+   +---+---+---+---+---+---+---+
| P |   |   |   |     * |   |     !    2|
+   +---+   +---+---+-%-+---+---+---+   +
| S                   O   O             |
+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSW
SSSSSSSSSW
SSSSSSSSSS
BSSSSMMMMM
BSSSMMSSSS
BBBBBBBBBB

lights 1
..........
..........
..........
xxxxx.....
..........
..........
)";

// La sala de control. Tres palancas para tres puertas, siempre lejos de lo que abren. La primera está en una sala con
// ventanas: desde ella se ve abrirse la puerta. Con la segunda se abre la del otro lado, y con la tercera, la de la salida,
// que está en la misma sala.
const char* const kControlDrawing = R"(mesh-maze 1
gravity: yes
levers: a b c

floor 1
+---+---+---+---+---+---+---+---+---+
| *     |       |     * |         b |
+   +---+   +   +   +---+   +---+---+
|           |           A           |
+   +---+---+-:-+-:-+-:-+---+---+---+
| S               a     C         E |
+   +---+---+-:-+-:-+-:-+---+---+---+
|               |       B           |
+   +   +---+   +   +---+   +---+   +
|   | *     |         *     |     c |
+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBSSS
BBBBBBSSS
WMMMMMTTT
BBBBBBSSS
BBBBBBSSS
)";

// Las islas. Cuatro sitios sin ningún paso entre ellos, cada uno de su material: solo los unen los teletransportes. La salida
// se ve desde el primero, por una ventana, y es el último al que se llega. En la isla de metal hay un vigilante, que no
// puede seguir a nadie fuera de ella.
const char* const kIslandsDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 4,1,3 4,1,1 6,1,1

floor 1
+---+---+---+---+---+---+---+---+---+-=-+
| x | *     |             z |           |
+   +---+   +   +---+   +---+   +---+   +
|     S     |     x |   | * |   |       |
+---+   +---+   +---+   +   +   +   +   +
=         y |          1    | y | * | a |
+---+-=-+---+---+---+---+---+---+-=-+---+
|   | E         A       |   |         z |
+---+---+---+   +---+   +---+   +---+   +
| *             |   |           |       |
+---+---+---+-=-+---+---+---+---+---+---+

walls 1
BBBMMMMTTT
BBBMMMMTTT
BBBMMMMTTT
SWWWSSSSSS
WWWWSSSSSS
)";

// La fragua. El suelo quema: celdas sueltas, que se cruzan sin pararse, y dos cristales al final de tramos más largos, que
// hay que pasar a saltos o dejándose algún corazón. Un ascensor sube y otro baja a la salida; entre los dos se puede ir
// derecho, por el fuego, o dar la vuelta.
const char* const kForgeDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+---+---+---+---+---+-=-+---+
=       |   |                 * |   |
+   +---+---+   +---+---+---+---+---+
|       |   |   |   |   |   |   |   |
+---+   +---+   +---+---+---+---+---+
| S                    L|   |   |   |
+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |  L    |
+---+   +---+---+---+---+---+---+   +
|   |             * |   |   |   | E =
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |               |
+---+---+---+---+---+   +---+   +   +
|   |   |   |   |   |   |   |   |   =
+---+   +---+---+---+   +-=-+---+   +
= *                             |   |
+---+---+---+   +---+---+-:-+   +   +
|   |   |   |   |   |   |   |       |
+---+---+---+   +---+---+---+---+---+
|   |   |   |     K |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

walls 1
BBBMMMMMM
BBBMMMMMM
BBBMMMSSS
BBBSSSSSS
BBBSSSSSS

walls 2
SSSMMMMMM
SSSMMMMMM
SSSMMMMMM
SSSMMMMMM
SSSMMMMMM

lights 1
..-..---.
.--------
......---
..-------
..---....

lights 2
-----....
--------.
--------.
-------..
---------

ground 1
....~~~..
.........
..~.~....
.........
..~~.....

ground 2
.........
.........
.~~.~.~~.
.........
.........
)";

// El templo. La salida, cerrada, está al lado del inicio, y el ídolo que la abre, justo debajo, al otro extremo del
// recorrido. A la ida se aprende el camino; a la vuelta hay que hacerlo corriendo, con un vigilante de ronda en medio.
const char* const kTempleDrawing = R"(mesh-maze 1
gravity: yes
escape: 40
guard 1: route 7,1,1 7,1,5

floor 1
+---+---+---+---+---+---+---+---+---+
|   |   |   | K   1         |   | * |
+---+---+---+   +---+---+   +---+   +
|   |   |   |   |   |   |          ^|
+---+---+---+   +---+---+   +---+---+
| R                         |   |   |
+---+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |          L|
+---+   +---+   +---+---+   +---+---+
|   | * |   |               |   |   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+-=-+---+---+
| * |   |   |   |                   |
+   +---+---+---+   +---+---+---+   +
|       |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+
= S                 |   |   |   |   |
+-=-+---+   +---+   +---+---+---+---+
| E         |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+   +
|   |   |   |   |                   =
+---+---+---+---+---+---+-=-+---+---+

walls 1
TTTSSSSSS
TTTSSSSSS
TTTSSSSSS
TTTSSSSSS
TTTSSSSSS

walls 2
BBBSSSSSS
BBBSSSSSS
BBBSSSSSS
BBBSSSSSS
BBBSSSSSS

lights 1
...------
...------
...------
...------
...------

lights 2
.........
.........
.........
.........
.........

ground 1
.........
.........
..~..~...
.........
.........

ground 2
......~..
.........
.........
.........
......~..
)";

// El archivo. Un poder para cada sitio: la esfera, para la sala de los dos centinelas, y las gafas, para la planta a
// oscuras. Al subir hay también un plano.
const char* const kArchiveDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: still
guard 3: route 5,2,5 7,2,5 7,2,1

floor 1
+---+---+---+---+---+---+---+---+---+
= S |   | * |   |   |   |   |   |   |
+   +---+   +---+---+---+---+---+---+
|     I |   | 1 |   |   |   |   |   |
+   +---+   +   +---+---+---+---+---+
|                                  ^|
+   +---+---+---+---+   +---+---+   +
|   |   |   |   |   | 2 |   |   |   |
+   +---+---+---+---+---+---+---+   +
| I |   |   |   |   |   |   | *     |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|           |   | 3         |   |   |
+   +---+   +---+   +---+   +---+---+
| * |   |   | N |   |   |   |   | M |
+---+---+   +   +   +---+   +---+   +
|   |   |                     N     =
+---+---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +---+   +---+---+
| E         |   |           |   |   |
+---+---+---+---+---+---+---+---+---+

walls 1
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW

walls 2
MMMMMMMMM
MMMMMMMMM
MMMMMMMMM
MMMMMMMMM
MMMMMMMMM

lights 1
.........
.........
.........
.........
.........

lights 2
xxxxxxxx.
xxxxxxxx.
xxxxxxxx.
xxxxxxxx.
xxxxxxxx.
)";

// El cebo. La llave, uno de los cristales y la pistola abren una pared al cogerlos, y detrás de cada una hay un vigilante.
// Las dos primeras están en una vuelta: se puede salir por cualquier lado. La pistola, en un rincón: hay que usarla.
const char* const kBaitDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: still
guard 3: still

floor 1
+---+---+---+---+---+---+-=-+---+---+
| *     |         a         |   |   |
+---+   +   +---+-&-+---+   +---+---+
|   |   |   |   | 1 |   |   |   |   |
+---+   +   +---+---+---+   +---+---+
= S                         A     E |
+---+   +   +---+---+---+   +   +---+
| 3 |   |   |   | 2 |   |   |   |   |
+-&-+   +   +---+-&-+---+   +   +---+
| P     |         *       ! |     * |
+---+---+---+---+---+---+-=-+---+---+

walls 1
WWBBBBBSS
WWBBBBBSS
WWBBBBBSS
WWBBBBBSS
WWBBBBBSS
)";

// El fuego cruzado. Dos tiradores encerrados detrás de un hueco, al fondo de los dos pasillos por los que hay que pasar: se
// avanza de recodo en recodo, entre bola y bola. El tercero anda suelto por el pasillo del cristal.
const char* const kCrossfireDrawing = R"(mesh-maze 1
gravity: yes
shooter 1: still
shooter 2: still
shooter 3: route 3,1,5

floor 1
+---+---+---+---+---+---+---+---+---+
= E                         : 2     |
+---+---+   +---+   +---+   +---+---+
|   |   | * |   | K |   |   |   |   |
+---+---+---+---+---+---+   +---+---+
= S                         : 1     |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   | * |   |   |   | * |
+---+---+   +---+   +---+   +---+   +
|   |   | V                       3 |
+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMBB
MMMMMMMBB
MMMMMMMBB
MMMMMMMBB
MMMMMMMBB
)";

// La pinza. Cuatro manzanas: siempre hay otro camino. Uno hace la ronda y, si persigue al jugador, los dos cazadores le cortan
// el paso por donde se va a la llave o a la puerta.
const char* const kPincerDrawing = R"(mesh-maze 1
gravity: no
guard 1: route 5,1,5
hunter 2: still
hunter 3: still

floor 1
+---+---+---+---+-=-+---+---+---+---+
| *               1               * |
+   +---+-A-+   +---+---+---+---+   +
|   | E     |   | 2 |   |   |   |   |
+   +---+---+   +   +---+---+---+   +
= S                                 |
+   +---+---+---+   +---+---+---+   +
|   |   |   |   |   |   | 3 |   |   |
+   +---+---+---+   +---+   +---+   +
| *                               a |
+---+---+---+---+-=-+---+---+---+---+

walls 1
BBBBSSSSS
BBBBSSSSS
BBBBSSSSS
BBBBSSSSS
BBBBSSSSS
)";

// La marisma. El vigilante del centro ve la calle de arriba y la de abajo; solo se pasa sin que lo note por donde hay niebla.
// El otro da la vuelta por la derecha.
const char* const kMarshDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: route 11,1,7

floor 1
+-=-+---+---+---+---+---+---+---+---+---+---+
|                                         2 |
+   +---+---+   +---+   +---+   +---+---+   +
|   |   |   | * |   |   |   |   |   |   |   |
+   +---+---+---+---+   +---+   +---+---+   +
|   |   |   |   |   |   |   | * |   |   |   |
+   +---+---+---+---+   +---+---+---+---+   +
| S       *           1 |   |   | E         =
+   +---+---+---+---+   +---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+---+---+   +---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+   +---+   +---+---+   +---+---+   +---+   +
|                                           |
+-=-+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSWWWW
SSSSSSSWWWW
SSSSSSSWWWW
SSSSSSSWWWW
SSSSSSSWWWW
SSSSSSSWWWW
SSSSSSSWWWW

fog 1
....~~~~~..
...~~~~~~..
.......~...
.~~~......~
...........
....~~~~...
....~~~~~..
)";

// La alarma. El centinela de la salida no se mueve de su sitio, pero ve el cruce del centro por una ventana. Los tres son
// astutos: si se deja ver ahí, acuden todos, y la salida queda libre para quien dé la vuelta por el otro lado.
const char* const kAlarmDrawing = R"(mesh-maze 1
gravity: yes
clever: yes
guard 1: route 11,1,1 11,1,7 1,1,7 1,1,1
guard 2: route 1,1,7 1,1,1 11,1,1 11,1,7
guard 3: still

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|                         1                 |
+   +---+---+   +---+   +---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+   +---+   +---+---+---+---+   +
|   |   |   | * |   |   |   |   |   |   |   |
+   +---+---+---+---+   +---+---+---+---+   +
=     S |   |   |   | *           E   3     =
+   +---+---+---+---+   +---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+---+---+   +---+---+---+---+   +
|   |   |   |   |   |   |   | * |   |   |   |
+   +---+---+---+---+   +---+   +---+---+   +
|                 2                         |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSBBBMMM
SSSSSBBBMMM
SSSSSBBBMMM
SSSSSBBBMMM
SSSSSBBBMMM
SSSSSBBBMMM
SSSSSBBBMMM
)";

// Buena compañía. Un solo pasillo que va y viene, con un vigilante en cada tramo: sin el amigo no hay por dónde pasar. Entre
// tramo y tramo hay un cuarto donde esconderse mientras recarga.
const char* const kCompanyDrawing = R"(mesh-maze 1
gravity: yes
guard 1: route 9,1,3
guard 2: route 3,1,5
guard 3: route 9,1,7

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
| S                                         |
+---+---+   +---+---+---+---+---+---+---+   +
|   |   | @ |   |   |   |   |   | *         =
+---+---+---+---+---+---+---+---+---+---+   +
|         1                                 |
+   +---+---+---+---+---+---+---+---+---+---+
=         * |   |   |   |   |   |   |   |   |
+   +---+---+---+---+---+---+---+---+---+---+
|                                 2         |
+---+---+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |   | *         =
+---+---+---+---+---+---+---+---+---+---+   +
| E       3                                 |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
WWWWWWWWWWW
WWWWWWWWWWW
BBBBBBBBBBB
BBBBBBBBBBB
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
)";

// El horno. Casi todo el camino quema, y un traje aguanta treinta segundos: da para pasar, o para ir a por los cristales del
// fondo. En medio hay una celda fresca, con un botiquín. El corazón de más, detrás de una puerta secreta, antes de entrar.
const char* const kFurnaceDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+-=-+---+---+---+---+---+---+
| *         |           |           |
+   +---+   +   +---+   +   +---+   +
| U |   |   =   |   |   |   |   |   |
+---+---+   +   +---+   +   +---+   +
= S             |   | K     |   | E =
+---+   +---+   +---+---+   +---+---+
| H ?   |   |   | * |   |   |   |   |
+---+   +---+   +   +---+   +---+---+
|   | U |   |                 * |   |
+---+---+---+---+---+---+---+---+---+

walls 1
BBBMMMMMS
BBBMMMMMS
BBBMMMMMS
BBBMMMMMS
BBBMMMMMS

lights 1
...-----.
...-----.
...-----.
...-----.
...-----.

ground 1
...~~~~~.
...~.~~..
...~..~..
...~~.~..
...~~~~~.
)";

// La carga. Diez balas para tres vigilantes, a cuatro cada uno: solo bastan con la fuerza, que se coge lo último y se gasta corriendo hacia la
// sala. Quien no quiera disparar tiene una puerta secreta que da la vuelta por abajo.
const char* const kChargeDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
shooter 2: still
hunter 3: still

floor 1
+---+-=-+---+---+---+---+---+---+---+---+
| V   K     |   |   | * |   |   |   |   |
+---+---+   +---+---+   +---+---+---+---+
|   |   |   |             2     |   |   |
+---+---+   +   +---+   +---+   +---+---+
= S   P     D             1           E =
+---+---+   +   +---+   +---+   +---+   +
|   |   |   |             3     |   |   |
+---+---+   +---+---+---+---+---+---+   +
| Q   *     ?             *             |
+---+---+---+---+---+---+---+---+---+---+

walls 1
WWWSSSSSMM
WWWSSSSSMM
WWWSSSSSMM
WWWSSSSSMM
WWWMMMMMMM

objects
crate 1,1,1 north 1
crate 3,1,1 east 2
barrel 3,1,1 north 1
vase 1,1,3 south 1
picture 3,1,2 west 3
lamp 3,1,3 up 1
lamp 6,1,3 up 2
sconce 4,1,2 north 1
sconce 4,1,4 south 1
sconce 8,1,2 north 1
sconce 8,1,4 south 1
vase 8,1,2 east 2
vase 8,1,4 east 3
vase 2,1,5 south 3
lamp 10,1,5 up 1
barrel 9,1,5 north 2
)";

// La galería. Los clavos barren el pasillo entero: hay que ir de hueco en hueco, justo detrás de una salva. En el segundo tramo
// vienen por la espalda, y da tiempo a correr más. Luego, una sala con tres filas, y al final otra delante de la salida.
const char* const kGalleryDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+-=-+---+-=-+---+-=-+---+-=-+---+-=-+---+
| S |   |   |   |   |   | * |   |   |   |
+   +---+   +---+   +---+   +---+   +---+
|                                       <
+---+---+---+---+---+---+---+---+---+   +
|   |   |   | K |   |   | * |   |   |   |
+---+---+---+   +---+---+   +---+---+   +
|                                       <
+   +---+-v-+---+-v-+---+-v-+---+---+-v-+
|                               | E     |
+---+   +   +   +   +   +   +   +---+   +
|   |                           |   |   |
+---+   +   +   +   +   +   +   +---+   +
|   |             *                     |
+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
BBBBBBBBBB
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
)";

// Malos vecinos. Un vigilante y, detrás, un tirador, en el único pasillo. Si se deja ver y se aparta, la bola le da al vigilante:
// se pelean, y entonces se pasa por su lado.
const char* const kNeighborsDrawing = R"(mesh-maze 1
gravity: yes
shooter 1: still
guard 2: still

floor 1
+---+---+-=-+---+---+---+---+---+-=-+
|           |   | * |   |   |   | * |
+   +---+   +---+   +---+---+---+   +
= S |   |                 1   2     =
+   +---+   +---+---+---+   +---+   +
|           |   |   |   | * |   | E |
+---+---+---+---+---+---+---+---+---+

walls 1
WWWBBBBBB
WWWBBBBBB
WWWBBBBBB
)";

// El leñador. A oscuras solo lo ven de cerca: da tiempo a pegar primero. En la calle iluminada hay que esperar en un hueco a que
// el de la ronda pase por delante.
const char* const kWoodcutterDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: still
guard 3: route 1,1,5 7,1,5

floor 1
+---+---+---+---+---+---+---+---+---+
| S   X               1             |
+---+---+---+   +---+---+---+---+   +
|   |   |   | * |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +
|                 2                 |
+   +---+---+---+---+   +---+---+---+
|   |   |   |   |   | * |   |   |   |
+   +---+---+   +---+---+   +---+---+
=                         3 | * | E =
+---+---+   +---+---+---+   +   +   +
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +
|   |   |   |   |   |   |           |
+---+---+---+---+---+---+---+---+---+

walls 1
WWWWWWWWS
SSSWSSSSS
SSSSSSSSS
SSSSSWSSS
BBBBBBBBB
BBBBBBBBB
BBBBBBBBB

lights 1
.-xxxxxxx
xxxxxxxxx
xxxxxxxxx
xxxxxxxxx
.........
.........
.........
)";

// La demolición. Por arriba se llega sin disparar, de hueco en hueco, pero los cristales están dentro del fuerte: dos paredes
// agrietadas y, entre ellas, el cuerpo de guardia.
const char* const kDemolitionDrawing = R"(mesh-maze 1
gravity: yes
guard 1: still
guard 2: still
guard 3: still

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|                                           <
+   +---+   +---+   +---+   +---+   +---+   +
|   |   |   |   |   |   | K |   |   |   |   |
+   +---+---+---+---+---+---+---+---+---+   +
|   |   |   |   | 1 |   |   |   |   |   |   |
+   +---+---+---+   +---+---+---+---+---+   +
|     J         % 2   !   * % *           E |
+   +---+---+---+   +---+---+   +---+---+---+
| S |   |   |   | 3 |   |   | * |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBBBBBB
BBBBBBBBBBB
BSSSMSSSSSB
SSSSMMMMMMM
SSSSMSSMSSS
)";

// La guarida. Una sala con pilares para cubrirse de las bolas, y el jefe delante de la salida. Por los lados, munición, una
// escopeta y un rifle de plasma; a él también le hacen daño los barriles y los clavos.
const char* const kLairDrawing = R"(mesh-maze 1
gravity: yes
boss 1: still
clever: yes

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   | E |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+
|   | *           O       O           * |   |
+---+   +   +---+   +   +   +---+   +   +---+
|   |       |   |     1     |   |       |   |
+---+   +   +---+   +   +   +---+   +   +---+
= G                                       Z =
+---+   +   +   +   +---+   +   +   +   +---+
|   >               |   |               <   |
+---+   +   +   +   +---+   +   +   +   +---+
|   |     O                       O     |   |
+---+   +   +---+   +   +   +---+   +   +---+
= K         |   |           |   |         ! =
+---+   +   +---+   +   +   +---+   +   +---+
|   |                                 * |   |
+---+---+---+---+---+-D-+---+---+---+---+---+
|   |   |   | V   P   S   ! ? H |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
SSSSSSSSSSS
)";

// El salón de los espejos. Un salón con pilares y espejos en las cuatro paredes, y un espectro que da vueltas por el borde: se
// cruza cuando los espejos lo enseñan al otro lado. Otro va y viene por el pasillo de la salida: antes de entrar hay que ver, en
// los charcos y en el espejo de cada punta, si se aleja.
const char* const kHallDrawing = R"(mesh-maze 1
gravity: yes
wraith 1: route 9,1,6 3,1,6 3,1,2 9,1,2
wraith 2: route 2,1,7 10,1,7

floor 1
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   | * |   |   |   | * |   |
+---+---+---+---+   +---+---+---+   +---+
|   |   |                           |   |
+---+---+   +---+   +---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +---+   +---+   +---+
| S                               1 |   |
+---+---+   +---+   +---+   +---+   +---+
| E |   |   |   |   |   | K |   |   |   |
+   +---+   +---+   +---+   +---+   +---+
|   |   |                             V |
+   +---+---+---+---+---+   +---+---+   +
|             2                       * |
+---+---+---+---+---+---+---+---+---+---+

walls 1
WWTTTTTTTW
WWTTTTTTTW
WWTTTTTTTW
WWTTTTTTTW
WWTTTTTTTW
WWTTTTTTTT
SSSSSSSSSS

objects
mirror 1,1,4 west 1
mirror 2,1,4 north 2
mirror 3,1,2 north 7
mirror 4,1,2 north 7
mirror 6,1,2 north 7
mirror 7,1,2 north 7
mirror 8,1,2 north 7
mirror 9,1,2 east 7
mirror 9,1,3 east 7
mirror 9,1,4 east 7
mirror 9,1,5 east 7
mirror 10,1,6 east 7
mirror 9,1,6 south 7
mirror 8,1,6 south 7
mirror 6,1,6 south 7
mirror 5,1,6 south 7
mirror 4,1,6 south 7
mirror 3,1,6 south 7
mirror 3,1,6 west 7
mirror 3,1,5 west 7
mirror 3,1,3 west 7
mirror 3,1,2 west 7
mirror 1,1,7 west 7
mirror 3,1,7 south 7
mirror 5,1,7 south 7
mirror 7,1,7 south 7
mirror 9,1,7 south 7
mirror 10,1,7 east 7
puddle 3,1,2 down 1
puddle 7,1,2 down 3
puddle 9,1,5 down 2
puddle 5,1,4 down 1
puddle 5,1,6 down 5
puddle 6,1,7 down 3
lamp 4,1,4 up 1
lamp 6,1,4 up 1
lamp 8,1,4 up 1
vase 2,1,4 south 2

characters
robot 7,1,4
)";

// La cisterna. Se da la vuelta a un paseo con dos vigilantes y, debajo, todo está inundado. La llave se ve por una ventana, en un
// cuarto sin puertas: se entra buceando, y se sale por el otro lado, junto a la puerta. Allí se respira. Los cristales quedan
// apartados: uno al fondo, donde casi no llega el aire, otro en un ramal y el otro arriba, a la vista.
const char* const kCisternDrawing = R"(mesh-maze 1
gravity: yes
clever: yes
guard 1: route 2,3,2 7,3,2 7,3,4 2,3,4
guard 2: route 6,3,4 2,3,4

floor 1
+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+
|   |  ^     *  ?e  |   |   |   |
+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+
|          ^|   |            *  |
+   +---+---+---+   +---+   +---+
|   |   |      ^        | K |   |
+   +---+   +---+---+---+   +---+
|           |   |   |  ^    |   |
+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+
|S              |   |*  |   |   |
+---+---+---+   +---+   +---+---+
|   | 1                     |   |
+---+   +---+---+---+---+   +---+
|   |   |   |      a|   |   |E  |
+---+   +---+---+-=-+---+   +   +
|   |                     2 A   |
+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSS
SSSSSSSS
SSSSSSSS
SSSSSSSS

walls 2
TTTTTTTT
TTTTTTTT
TTTTTTTT
TTTTTTTT

walls 3
SSSSSSSS
SSSSSSSS
SSSTTSSS
SSSSSSSB

lights 1
........
........
........
.xxx....

lights 2
........
-..-...-
-..-.-..
.-..-...

water 1
........
........
........
.~~~~...

water 2
........
~~~.~~~~
~.~~~~~.
~~~..~~.
)";

const char* const kCellarDrawing = R"(mesh-maze 1
gravity: yes
clever: yes
guard 1: still
guard 2: still

floor 1
+---+---+---+---+---+---+---+---+---+
| *    ^  T                 |  ^    |
+---+---+---+-:-+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+   +
|   |   |   |             1         |
+---+---+---+   +---+---+---+---+   +
|   |   |   |   |   |   |   |   | * |
+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
| S     |   |   |   |   |   |     T |
+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   | * |   |   |
+---+---+---+---+---+---+   +---+   +
|   | E |   |   |   |   |   |   |   |
+---+   +---+---+---+---+   +---+   +
|   |         2                     |
+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBBSS
BBBSBBBBS
BBBSBBBBS
BBBSBBBBS
BBBSBBBBB

walls 2
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
BBBBBBBBB

vaults 1
v.vvvvv.v
...v..v.v
...vvvvvv
...v....v
...v.....

vaults 2
vv.....vv
........v
......v.v
.v....v.v
.vvvvvvvv

lights 1
.........
.........
.........
...-.....
...-.....

lights 2
.........
.........
......x.-
......x.-
..xxxxxx-

objects
barrel 1,1,1 south 1
barrel 5,1,1 north 2
crate 6,1,1 north 3
shelf 3,1,1 north 1
shelf 5,1,3 north 1
shelf 6,1,3 south 1
shelf 8,1,3 north 1
barrel 9,1,4 south 3
sconce 7,1,2 west 2
lamp 7,1,3 up 1
lamp 4,1,1 up 1
sconce 9,1,2 east 1
lamp 4,1,3 up 2
picture 1,2,1 north 4
plant 1,2,1 west 1
shelf 9,2,1 north 1
lamp 9,2,1 up 1
crate 7,2,3 north 1
sconce 2,2,4 west 1
)";

// Los jardines. Un estanque con un pozo en medio, al que se llega por los cuatro lados, y dos vigilantes que dan vueltas y lo cruzan: se
// chapotea por un lado y, mientras van a mirar, se entra por otro. Abajo, el desagüe es un anillo con agua tóxica en charcos de dos
// celdas, y la llave está al fondo. El otro pozo está lleno hasta el techo y guarda un cristal: para él es el traje, aunque sin él
// también se llega, a costa de los corazones que devuelven las fuentes.
const char* const kGardensDrawing = R"(mesh-maze 1
gravity: yes
clever: yes
guard 1: route 4,2,1 8,2,1 8,2,2 6,2,2 3,2,2 1,2,3 1,2,1
guard 2: route 7,2,4 5,2,4 5,2,6 9,2,6 9,2,3 7,2,3

floor 1
+---+---+---+---+---+---+---+---+---+
|   |         a                 |   |
+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+   +---+
|   |              ^          * |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |  ^        |
+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |   | * |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+-=-+---+---+---+---+-=-+---+---+
|             1   W             | E |
+   +---+-:-+---+   +---+-:-+   +   +
|   |                       |   |   |
+   +---+   +   +   +   +   +   +-A-+
=                                   |
+   +---+   +   +   +   +   +---+   +
|   |   |                 2   * |   =
+   +---+---+   +   +---+---+---+   +
|   | U |   |   |   |   |   |   |   |
+   +   +---+   +   +---+   +---+   +
| S             |         W         |
+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMM
MMMMMMMMM
MMMMMMMMM
SSSSSSSSS
SSSSSSSSS
SSSSSSSSS

walls 2
BBBBBBBBB
BBSSSSSBB
BSSSSSSBB
BBSSSSSSB
BBBBBBSBB
BBBBBBBBB

lights 1
.xxxxxxx.
.xxxxxxx.
.xxxxxxx.
.........
......xxx
......xxx

water 1
.x...xx..
.x.....x.
..xx.xx..
.........
......XXX
........X

water 2
.........
..-----..
..--.--..
..------.
.........
.........

objects
plant 1,2,1 west 1
plant 1,2,4 west 2
plant 1,2,6 south 3
plant 4,2,6 east 2
plant 5,2,6 west 1
plant 8,2,1 east 3
plant 9,2,6 east 1
plant 9,2,2 east 2
plant 2,2,2 north 3
plant 3,2,4 south 1
plant 7,2,2 east 2
vase 2,2,2 west 2
vine 1,2,2 west 1
vine 4,2,5 west 2
vine 5,2,5 east 3
vine 9,2,5 east 1
vine 6,2,2 north 2
vine 3,2,4 west 3
vine 6,2,4 south 1
vine 7,2,5 west 2
vine 4,2,1 north 1
sconce 4,2,2 north 2
sconce 7,2,4 south 2
sconce 2,2,5 north 1
sconce 8,2,4 north 2
sconce 9,2,5 west 2
lamp 3,2,1 up 1
lamp 7,2,1 up 1
lamp 1,2,3 up 1
lamp 3,2,6 up 1
lamp 7,2,6 up 1
lamp 8,2,3 up 1
lamp 4,2,4 up 2
lamp 6,2,2 up 2
outlet 4,1,3 north 1
outlet 3,1,3 south 5
outlet 2,1,1 north 2
outlet 6,1,1 south 4
outlet 8,1,2 east 1
barrel 2,1,3 south 2
barrel 8,1,3 south 1
crate 5,1,1 south 2
drain 2,1,3 down 4
drain 8,1,1 down 5
sconce 4,1,1 north 3
sconce 5,1,3 north 6
lamp 8,1,3 up 5
)";

// La fábrica, con tres cosas de DOOM. En la nave fallan las luces, y a oscuras se cruza por detrás del vigilante. Al fondo de la fila
// de prensas está la palanca, y hay que deshacer el camino antes de que se cierre la puerta. Arriba, el vigilante da vueltas a un
// anillo con una prensa junto a la entrada: quien se deja ver desde ahí, o rompe una botella debajo, se lo quita de encima.
const char* const kFactoryDrawing = R"(mesh-maze 1
gravity: yes
name: The factory
tip: When the lights go out, cross. When a crusher goes up, run. And whoever runs after you never looks up.
seed: h40
clever: yes
levers: a
timed: a
guard 1: route 4,1,3 9,1,3 9,1,5 2,1,5 2,1,3
guard 2: route 3,2,1 8,2,1 8,2,6 3,2,6
guard 3: still only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
| a           3   *                     |   |
+---+---+---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+
|   | T       1                         |  ^|
+---+   +---+---+   +---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+   +---+   +
|   | K           k                 A       |
+---+---+   +---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+---+
| S                               * |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+-=-+---+---+-=-+---+---+---+---+
|   |   | 2                                 =
+---+---+   +---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+   +
= E         |   | *             |   |   |   |
+---+---+   +---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   |   | T |
+---+---+   +---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   |   |   =
+---+---+   +---+---+---+---+   +---+---+   +
|   |   |                     k             |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
BBBBBBBBBBB
BBBBBBBBBBB

walls 2
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM

lights 1
...........
...........
.~~~~~~~~..
.~~~~~~~~..
.~~~~~~~~..
...........
...........

lights 2
..~~~~~~...
..~~~~~~...
..~~~~~~...
..~~~~~~...
..~~~~~~...
..~~~~~~...
...........

ceiling 1
..v.v.v....
...........
...........
...........
...........
...........
.....v.....

ceiling 2
....v...v..
...........
......v....
...........
...........
.....v.....
...........

sounds
machine 5,1,4 8
machine 8,2,4 8

signs
plaque 8,1,5 north Danger: moving machinery

objects
barrel 1,1,7 west 1
crate 2,1,7 north 2
crate 4,1,7 south 1
barrel 5,1,7 north 2
crate 7,1,7 south 3
barrel 9,1,7 east 1
barrel 9,1,7 south 2
crate 9,1,7 north 1
crate 2,1,3 west 1
barrel 3,1,3 north 1
crate 4,1,5 south 2
barrel 7,1,3 north 2
crate 9,1,3 north 3
barrel 9,1,5 south 1
crate 6,1,5 south 1
barrel 2,1,5 west 2
shelf 6,1,3 north 1
shelf 5,1,5 south 1
crate 10,1,1 north 2
barrel 10,1,1 east 1
crate 1,1,1 south 1
crate 11,1,5 south 2
barrel 11,1,5 east 2
barrel 3,2,1 west 1
crate 7,2,1 south 1
crate 3,2,6 west 2
barrel 4,2,6 south 1
crate 8,2,4 east 1
barrel 7,2,6 north 2
crate 11,2,6 south 3
barrel 10,2,6 south 1
shelf 11,2,2 east 1
barrel 1,2,3 north 1
crate 5,2,3 west 1
outlet 3,1,1 north 4
outlet 7,1,3 south 5
outlet 9,1,4 east 1
outlet 6,2,1 south 2
outlet 9,2,6 north 3
drain 4,1,5 down 4
drain 8,1,3 down 5
drain 8,2,2 down 4
lamp 2,1,7 up 2
lamp 4,1,7 up 5
lamp 7,1,7 up 2
lamp 3,1,3 up 2
lamp 7,1,3 up 2
lamp 9,1,4 up 2
lamp 3,1,5 up 2
lamp 7,1,5 up 2
lamp 5,1,4 up 2
lamp 9,1,1 up 2
lamp 6,1,1 up 8
lamp 2,1,1 up 2
lamp 10,1,5 up 2
lamp 11,2,3 up 8
lamp 4,2,1 up 2
lamp 7,2,1 up 2
lamp 3,2,4 up 2
lamp 8,2,5 up 2
lamp 5,2,6 up 8
lamp 5,2,3 up 2
lamp 2,2,3 up 2
lamp 11,2,1 up 2

characters
robot 4,1,7
)";

// El nivel oculto, al que se llega por la salida secreta del aljibe. Es el laberinto de ladrillo de un salvapantallas de los años noventa:
// una sola planta, sin vigilantes, y una rata. El cristal más escondido está detrás de una puerta secreta.
const char* const kSaverDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|S          |                       |        *  |
+---+---+   +   +---+---+---+---+   +   +   +---+
|       |   |   |               |       |       |
+   +   +   +   +   +---+---+   +---+   +---+   +
|   |       |E  |           |               |   |
+   +---+---+---+   +---+   +---+   +   +---+   +
|   |               |       |       |       |   |
+   +---+   +   +---+   +   +   +---+   +   +   +
|           |           |   |   |       |       |
+   +---+---+---+---+---+   +   +   +---+---+   +
|       |*              |       |   |*  ?   |   |
+   +   +---+---+   +   +   +   +   +---+   +   +
|   |       |       |       |                   |
+   +---+   +   +---+   +   +   +---+   +   +---+
|       |       |*      |   |       |   |       |
+   +   +---+   +---+---+   +---+---+   +---+   +
|   |       |   |           |       |   |*  |   |
+   +---+   +---+   +---+---+   +   +   +   +   +
|       |                       |               |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB

characters
critter 11,1,1
)";

// La mina inundada. El río da vueltas siempre hacia el mismo lado y sube a cinco sitios: las dos puntas de la galería del oeste, dos
// cámaras sin más salida que él, con una persona cada una, y la galería del este, con la tercera y la salida. A contracorriente no
// llega el aire para dar la vuelta. Arriba, cada galería tiene su vigilante, y dentro del agua no entra ninguno.
const char* const kMineDrawing = R"(mesh-maze 1
gravity: yes
name: The mine
tip: The river goes round and round: ride it, and count your air. Nobody gets out until everybody is with you.
seed: h41
clever: yes
guard 1: route 1,2,1 1,2,7 4,2,7 4,2,1
guard 2: route 10,2,7 12,2,7 12,2,1 10,2,1

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |  ^       ^        |   |   |   |
+---+---+---+---+   +---+   +---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+   +---+   +---+---+---+
|   |   |   |   |   |   | * |   |  ^|   |   |   |
+---+---+---+---+   +---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+   +---+---+---+
|   |   |   |   |  ^       ^        |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|             1 |   | Y       K |   | 2         |
+   +   +---+   +---+---+   +---+---+   +   +   +
|   | * |   |       |   |   |   |   |   | E |   |
+   +---+---+   +---+---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+   +---+---+---+---+---+   +---+   +
|               |   |   |   |   |               |
+   +---+---+   +---+---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+   +---+---+---+---+---+   +---+   +
|   | S |   |       |   |   |   |   |   | Y |   |
+   +   +---+   +---+---+   +---+---+   +   +   +
|               |   | Y       * |   |           |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS

walls 2
WWWWSBBBSWWW
WWWWSBBBSWWW
WWWWSBBBSWWW
WWWWSBBBSWWW
WWWWSBBBSWWW
WWWWSBBBSWWW
WWWWSBBBSWWW

vaults 1
............
.....b.bb...
....b.b.b...
....b.b.....
....b...b...
.....b.bb...
............

vaults 2
bbbb.bbb.bbb
bb.bb.b..bbb
b..b.....b.b
bbbb....bbbb
b..b.....b.b
bb.bb.b..bbb
bbbb.bbb.bbb

corners
tm rs um gr sm kr kn ym um xr ev ss lm
mq cl lj oq .. .. .. .. .. .. we ep dl
mw gs tp rv .. .. .. .. .. .. wk qi ek
qj kd jb pw .. .. .. .. .. .. ic sn gu
mp ne hd qm .. .. .. .. .. .. sd iq mr
ql ii sx ps .. .. .. .. .. .. rj na lx
ry oj oc ti .. .. .. .. .. .. eo mp mj
mg ue jm fl .. om vm if eb li lm fm im

lights 2
-----...----
-----...----
-----...----
-----...----
-----...----
-----...----
-----...----

water 1
............
....~~~~~...
....~.~.~...
....~.~.~...
....~...~...
....~~~~~...
............

current 1
............
....>>>>v...
....^...v...
....^...v...
....^...v...
....^<<<<...
............

sounds
dripping 7,1,4 8
dripping 4,2,4 8

signs
board 4,2,7 east Old gallery. Do not put out your lamp

objects
crate 1,2,1 north 6
crate 2,2,1 north 2
crate 3,2,1 south 5
barrel 4,2,1 north 2
barrel 6,2,1 west 6
barrel 8,2,1 east 1
crate 10,2,1 north 1
crate 11,2,1 north 6
crate 1,2,2 west 4
barrel 4,2,2 west 1
vine 5,1,4 west 2
crate 1,2,4 west 3
vine 9,2,4 west 5
crate 12,2,4 east 3
barrel 10,2,5 east 2
vine 6,1,6 north 5
barrel 4,2,6 west 2
crate 11,2,6 north 2
crate 12,2,6 east 2
barrel 1,2,7 south 1
crate 2,2,7 south 4
crate 3,2,7 north 1
barrel 6,2,7 north 1
crate 11,2,7 south 2
lamp 1,2,1 up 5
sconce 6,2,1 south 2
lamp 8,2,1 up 7
lamp 10,2,1 up 6
lamp 11,2,1 up 5
lamp 2,2,2 up 5
lamp 10,2,2 up 6
sconce 1,2,3 east 5
lamp 12,2,3 up 4
sconce 2,2,4 south 4
sconce 3,2,4 south 5
sconce 11,2,4 north 4
sconce 10,2,5 west 4
lamp 9,1,6 up 6
sconce 1,2,6 east 4
sconce 10,2,6 west 4
sconce 1,2,7 west 5
lamp 8,2,7 up 1
puddle 6,2,7 down 3
)";

// La prisión. Una cámara vigila la galería de las celdas, otra la de abajo y otra la planta de los vigilantes, donde está la llave.
// Cada celda es un sitio donde no ven: se espera dentro a que miren a otro lado. A quien va derecho lo pillan siempre.
const char* const kPrisonDrawing = R"(mesh-maze 1
gravity: yes
name: The prison
tip: The cameras take turns to look down each corridor. Wait inside a cell until they look away, and don't leave without the prisoner.
seed: h42
clever: yes
guard 1: route 7,1,4 7,1,1 12,1,1 12,1,4
guard 2: route 3,2,4 7,2,4 7,2,7 3,2,7

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |             1        ^|
+---+---+---+---+---+---+   +---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +---+---+---+---+   +
|   | S |   |   |   |   |   |   | T |   |   |   |
+---+   +---+   +---+   +   +---+   +---+   +   +
|                         w                     |
+---+---+   +---+   +---+   +---+   +---+-A-+   +
|   |   |   |   |   |   |   |   | * |   | Y |   |
+---+---+---+---+---+---+   +---+---+---+---+   +
|   |   |   | * |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+---+---+---+   +
|  ^                      w                   E |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |               |
+---+---+---+---+---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+   +
|   |   |   |   | * |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+   +---+---+   +
| a                       w                     |
+---+---+   +---+---+---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+   +---+---+   +---+---+
|   |   | 2 |   | * |   |   |   |   | P |   |   |
+---+---+   +---+   +---+   +---+---+---+---+---+
| !                         |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMMMM
MMMMMMMMMMMM
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
MMMMMMMMMMMM
MMMMMMMMMMMM

walls 2
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB
BBBBBBBBBBBB

lights 1
------------
------------
------------
............
------.-----
------.-----
------.-----

lights 2
------------
------------
------------
........----
------------
------------
------------

sounds
dripping 3,1,4 8

signs
note 2,1,4 south Day 412. Nobody has come to see me yet

objects
crate 7,1,1 north 3
crate 8,1,1 north 6
crate 9,1,1 south 6
crate 12,1,1 north 1
crate 9,2,1 west 1
crate 7,1,2 west 1
barrel 4,1,3 east 5
barrel 11,1,3 east 3
barrel 2,2,4 south 3
barrel 4,2,4 north 3
crate 5,2,4 south 3
barrel 10,2,4 north 2
barrel 3,1,5 south 5
crate 3,2,5 east 1
crate 7,1,6 east 6
crate 12,1,6 west 5
barrel 5,2,6 east 4
crate 10,2,6 west 3
crate 7,1,7 south 4
barrel 9,1,7 north 1
crate 2,2,7 north 4
barrel 7,2,7 south 2
outlet 7,1,1 west 1
sconce 11,1,1 north 5
sconce 12,2,1 east 5
outlet 12,1,2 west 4
lamp 9,2,2 up 6
lamp 7,1,3 up 5
sconce 11,1,3 north 6
sconce 5,2,3 east 4
sconce 9,2,3 east 6
drain 8,1,4 down 6
drain 11,1,4 down 6
sconce 12,1,4 east 2
lamp 1,2,4 up 1
sconce 2,2,4 north 9
drain 4,2,4 down 6
drain 7,2,4 down 3
drain 11,2,4 down 6
sconce 12,2,4 south 5
sconce 7,1,5 east 3
drain 7,1,6 down 1
drain 12,1,6 down 6
lamp 5,2,6 up 6
outlet 7,2,6 west 2
lamp 10,2,6 up 4
drain 3,1,7 down 4
lamp 5,1,7 up 4
sconce 8,1,7 south 6
lamp 10,1,7 up 6
lamp 1,2,7 up 5
sconce 4,2,7 south 4
lamp 5,2,7 up 6
drain 6,2,7 down 3
puddle 7,1,1 down 5
puddle 2,1,4 down 6
puddle 3,1,4 down 6
puddle 9,1,4 down 5
puddle 12,1,4 down 6
puddle 2,2,4 down 5
puddle 10,2,5 down 4
puddle 7,2,6 down 6
)";

// El laboratorio. La careta está al otro lado de una nube corta, que se cruza sin respirar. Después, el gas es el camino: los
// vigilantes lo cruzan sin notarlo, pero dentro tampoco ven. Por fuera se va antes y se ve bien, y ellos también ven.
const char* const kLaboratoryDrawing = R"(mesh-maze 1
gravity: yes
name: The laboratory
tip: The gas chokes you, not the guards, but nobody sees through it. Hold your breath to reach the mask, and hide in the clouds.
seed: h43
clever: yes
guard 1: route 5,1,1 5,1,4 11,1,4 11,1,1
guard 2: route 9,2,3 4,2,3 4,2,6 9,2,6
hunter 3: random only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |             1                ^|
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |                           |   |
+---+---+---+---+   +---+---+   +---+---+---+---+
|   |   |   |   |   |   |*      |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|*  |   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+---+   +---+---+---+---+---+---+---+
|S                   m  |   |   |  ^    A    E  |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |               |
+---+---+---+---+---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+   +
|   |*                              |   |   |   |
+---+   +   +   +---+---+---+---+   +---+---+   +
|   |           |   |   |   |   | 2 |   |   |*  |
+---+   +   +   +---+---+---+---+   +---+---+---+
|   |a    3     |   |   |   |   |   |   |   |   |
+---+   +   +   +---+---+---+---+   +---+---+---+
|   |                 K             |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
TTTTTTTTTTTT
TTTTTTTTTTTT
TTTTTTTTTTTT
MMMMMMMMMMMM
MMMMMMMMMMMM
TTTTTTTTTTTT
TTTTTTTTTTTT

walls 2
MMMMMTTTTTTT
MMMMMTTTTTTT
MMMMMTTTTTTT
MMMMMTTTTTTT
MMMMMTTTTTTT
MMMMMTTTTTTT
MMMMMTTTTTTT

lights 1
............
............
............
.....-----..
............
............
............

lights 2
-----.......
-----.......
-----.......
-----.......
-----.......
-----.......
-----.......

gas 1
............
............
............
.....vvvvv..
......vv....
............
..yy........

gas 2
............
............
.gggg.......
.ggg........
.ggg........
.gggg.......
............

signs
plaque 5,1,1 north Do not feed the samples

objects
crate 6,1,1 south 2
crate 11,1,1 north 2
crate 9,2,2 east 1
crate 12,2,2 east 1
crate 3,2,3 north 3
barrel 5,1,4 west 6
crate 7,1,5 west 3
crate 2,2,5 west 6
barrel 3,2,6 south 3
crate 4,2,6 south 1
crate 6,1,7 south 2
crate 9,1,7 west 2
crate 11,1,7 north 1
sconce 5,1,1 north 3
sconce 8,1,1 north 1
sconce 9,1,1 south 3
drain 10,1,1 down 2
lamp 9,2,1 up 7
sconce 11,2,1 north 3
outlet 11,1,2 east 2
outlet 9,2,2 west 4
sconce 12,2,2 west 2
lamp 11,1,3 up 2
sconce 8,2,3 south 1
outlet 9,2,3 east 1
outlet 7,1,4 north 5
outlet 9,1,4 south 5
drain 4,2,4 down 5
lamp 7,1,5 up 3
outlet 8,1,5 east 6
lamp 2,2,5 up 4
outlet 4,2,5 east 1
lamp 5,1,6 up 1
sconce 5,2,6 south 6
lamp 6,2,6 up 3
sconce 3,1,7 south 7
sconce 9,1,7 north 2
puddle 6,1,1 down 4
puddle 11,1,2 down 1
puddle 6,2,3 down 6
puddle 9,2,3 down 2
puddle 7,1,4 down 1
puddle 9,1,4 down 6
puddle 8,1,5 down 4
puddle 6,1,7 down 2
)";

// El tren. Dentro hay un pasillo con compartimentos donde meterse y, encima, el techo: a cada vagón se le puede dar la vuelta por
// el otro lado. La llave está en el vagón restaurante, el único que hay que pisar. El bicho, en su compartimento: por el pasillo iría
// abriendo puertas, y los vigilantes verían más.
const char* const kTrainDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# ground: . cool, ~ red hot: standing on it burns.
# fog: . clear, ~ foggy: nobody sees far through it.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# T two bottles to throw: the guards go to see what broke.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
name: The train
tip: If somebody walks the corridor, go over the roof. If somebody walks the roof, go in. The engine driver's key is in the dining car.
seed: h44
gravity: yes
clever: yes
guard 1: route 6,1,1 10,1,1 10,1,2 9,1,2 10,1,2 10,1,1
guard 2: route 6,2,1 10,2,1 10,2,2 6,2,2
guard 3: route 14,1,1 12,1,1 12,1,2 14,1,2

floor 1
+-=-+-=-+-=-+-=-+---+-=-+-=-+-=-+-=-+-=-+---+-=-+-=-+-=-+-=-+---+-=-+---+-=-+-=-+
|S              D   D 1                 D   D         3     D   A            E  |
+   +---+---+-D-+   +-D-+-D-+-D-+---+-D-+   +   +   +   +   +   +   +---+   +---+
|    T  |*      |  ^|       |*  | K     |  ^|            a  |  ^|   |   |*  |   |
+-=-+-=-+-=-+---+---+-=-+-=-+-=-+-=-+-=-+---+-=-+-=-+-=-+-=-+---+---+---+---+---+

floor 2
+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+---+---+---+---+
|*                    2                                         |   |   |   |   |
+   +   +---+---+   +   +---+   +---+   +   +   +---+   +---+   +---+---+---+---+
|       |   |   |   |                   |   |           |   |   |   |   |   |   |
+-:-+-:-+---+---+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+-:-+---+-:-+---+---+---+---+

walls 1
WWWWMWWWWWMWWWWMMMMM
WWWWMWWWWWMWWWWMMMMM

walls 2
MMMMMMMMMMMMMMMMMMMM
MMMMMMMMMMMMMMMMMMMM

lights 1
....-.....-....-....
....-.....-....-....

lights 2
--------------------
--------------------

ground 1
.................~..
....................

ground 2
....................
....................

fog 1
....................
....................

fog 2
...........~~~~~....
...........~~~~~....

triggers
take 15,1,2 say There is nobody in the engine. Who is driving this train?

objects
crate 5,1,1 north 4
crate 16,1,1 north 4
picture 2,1,2 east 6
shelf 4,1,2 east 5
crate 8,1,2 west 5
picture 9,1,2 west 4
shelf 10,1,2 east 1
barrel 16,1,2 south 4
barrel 17,1,2 west 2
lamp 2,1,1 up 3
lamp 1,1,2 up 8
sconce 6,1,2 west 4
lamp 12,1,2 up 3
sconce 15,1,2 east 5

characters
robot 10,2,2
critter 7,1,2
)";

// El faro. Una escalera que da vueltas alrededor de un hueco: se sube planta a planta, cada una con su vigilante, y desde arriba se
// baja de golpe, cayendo. Al fondo del hueco está la puerta de la salida, que se ve desde el inicio.
const char* const kLighthouseDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# fog: . clear, ~ foggy: nobody sees far through it.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# T two bottles to throw: the guards go to see what broke.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
name: The lighthouse
tip: The exit is right there, behind the glass, and its key, on the eighth floor. There is a much shorter way down.
seed: h45
gravity: yes
clever: yes
guard 1: route 2,3,3 3,3,3 3,3,1 1,3,1 1,3,2 1,3,1 3,3,1 3,3,3
guard 2: route 3,5,3 3,5,1 2,5,1 3,5,1 3,6,1 1,6,1 1,6,2 1,6,1 3,6,1 3,5,1
guard 3: route 2,7,1 1,7,1 1,7,3 3,7,3 3,7,2 3,7,3 1,7,3 1,7,1

floor 1
+---+---+---+
|          ^|
+   +---+---+
|   |  ^|   |
+   +-A-+---+
|S  =    E  |
+---+---+---+

floor 2
+-:-+---+-:-+
:           :
+   +---+   +
|   |  ^|   |
+   +---+   +
:  ^     *  :
+-:-+---+-:-+

floor 3
+---+-=-+---+
|          ^|
+   +---+   +
=   =  ^|   =
+   +---+   +
|     1     |
+---+-=-+---+

floor 4
+-=-+---+-=-+
=T          =
+   +---+   +
|   =  ^|   |
+   +---+   +
=  ^        =
+-=-+---+-=-+

floor 5
+---+-=-+---+
|          ^|
+   +---+   +
=   =* ^|   =
+   +---+   +
|         2 |
+---+-=-+---+

floor 6
+-=-+---+-=-+
=           =
+   +---+   +
|   =  ^|   |
+   +---+   +
=  ^     *  =
+-=-+---+-=-+

floor 7
+---+-=-+---+
|     3    ^|
+   +---+   +
=   =  ^|   =
+   +---+   +
|           |
+---+-=-+---+

floor 8
+-:-+-:-+-:-+
:*          :
+   +   +   +
:   |   |   :
+   +---+   +
:        a  :
+-:-+-:-+-:-+

walls 1
SSS
SSS
SSS

walls 2
TTT
TST
TTT

walls 3
BBB
BSB
BBB

walls 4
TTT
TST
TTT

walls 5
BBB
BSB
BBB

walls 6
TTT
TST
TTT

walls 7
BBB
BSB
BBB

walls 8
MMM
MMM
MMM

lights 1
.--
...
...

lights 2
...
...
...

lights 3
...
...
...

lights 4
~~~
~~~
~~~

lights 5
~~~
~~~
~~~

lights 6
xxx
...
...

lights 7
...
...
...

lights 8
...
...
...

fog 1
...
...
...

fog 2
~~~
~~~
~~~

fog 3
...
...
...

fog 4
...
...
...

fog 5
...
...
...

fog 6
...
...
...

fog 7
...
...
...

fog 8
...
...
...

sounds
waves 2,1,2 8
wind 2,8,2 8

signs
note 1,3,1 north I have left the key at the very top, next to the light. The keeper

triggers
take 3,8,3 sound 2,8,2 thunder

objects
barrel 1,1,1 north 6
barrel 1,7,1 north 3
crate 3,7,1 north 1
crate 3,3,2 west 6
crate 3,5,2 west 3
crate 3,6,2 east 1
crate 2,4,3 south 1
drain 3,1,1 down 1
lamp 2,3,1 up 3
outlet 1,5,1 north 2
lamp 2,6,1 up 4
lamp 3,6,1 up 5
sconce 2,7,1 south 3
lamp 2,8,1 up 1
lamp 3,8,1 up 2
sconce 1,1,2 west 5
lamp 1,2,2 up 2
sconce 3,2,2 east 1
sconce 3,4,2 east 3
sconce 2,5,2 south 5
drain 3,8,2 down 3
sconce 2,1,3 south 2
drain 2,5,3 down 4
sconce 3,5,3 east 2
lamp 2,6,3 up 1
lamp 3,6,3 up 2
sconce 1,7,3 south 4
lamp 3,8,3 up 6
puddle 1,6,1 down 4
puddle 1,8,1 down 6
)";

// El mecanismo. Sin vigilantes: tres palancas, y las tres puertas se cierran solas. A la ida se aprende el camino, y a la vuelta se
// corre entre clavos y prensas. De detrás de una puerta cerrada siempre se puede salir.
const char* const kClockworkDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# < > ^ v in a wall: a nail trap, and where it shoots.
# levers: the keys that are levers: pulling one opens its door from afar.
# timed: the levers whose door closes again after a few seconds.
# ground: . cool, ~ red hot: standing on it burns.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
name: The clockwork
tip: Nobody is after you here, except the time: every lever opens its door only for a while. Learn the way back before you pull.
seed: h46
gravity: yes
levers: a b c
timed: a b c

floor 1
+---+---+---+---+---+---+---+---+---+
|b                                  |
+---+   +---+---+   +---+---+---+   +
|   | K |   |   |   |   |   |   |   |
+-v-+---+---+---+   +---+---+---+   +
|           |   |   |   |   |   |   |
+   +---+   +---+-A-+---+---+---+   +
|   |   |   |   |   |   |   |   |   |
+   +---+   +---+   +---+---+---+   +
|       |        S  |   |   |   |*  |
+   +---+---+---+   +---+---+---+---+
|   |   |   |   |  ^|   |   |   |   |
+   +---+---+---+-C-+---+---+---+---+
|    *  |   |   |    *  |   |   |   |
+   +---+---+---+   +---+---+---+---+
|        a  |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+
|   |   |   |   |E  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |*  |   |
+---+---+---+---+   +---+---+   +-v-+
|   |   |   |   |       B           |
+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |       |
+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |c              |
+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMM
MMMMMMMMM
SSSMMMMMM
SSSWWWMMM
SSSWWWMMM
SSSWWWMMM
SSSMMMMMM
SSSMMMMMM
SSSMMMMMM

walls 2
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW
WWWWWWWWW

lights 1
.........
.........
.........
.........
.........
.........
.........
.........
.........

lights 2
.........
.........
.........
.........
.........
....-----
....-----
....-----
....-----

ground 1
......~~.
.........
........~
.........
.........
.........
.........
.........
.........

ground 2
.........
.........
.........
.........
.........
.........
.........
.........
.........

ceiling 1
..v......
....v....
.........
.........
.........
.........
.........
....v....
.........

ceiling 2
.........
.........
.........
.........
.........
.........
....v....
.........
.......v.

sounds
clock 3,1,5 8
clock 9,1,5 8

objects
barrel 1,1,1 west 5
crate 2,1,1 north 2
crate 4,1,1 south 1
barrel 2,1,2 south 6
crate 9,1,2 west 2
vine 2,1,3 north 6
crate 5,1,3 west 5
barrel 9,1,4 west 6
barrel 1,1,5 west 5
vine 2,1,5 east 5
crate 9,1,5 south 5
vine 1,1,6 east 4
crate 8,2,6 north 2
vine 1,1,7 west 1
barrel 5,1,7 west 3
crate 6,1,7 east 2
crate 6,2,7 south 2
crate 8,2,7 south 2
crate 3,1,8 south 1
crate 9,2,8 east 5
crate 6,2,9 north 5
lamp 1,1,1 up 2
lamp 4,1,1 up 3
sconce 8,1,1 north 2
sconce 9,1,1 east 1
drain 3,1,3 down 3
drain 9,1,4 down 5
drain 1,1,5 down 1
lamp 4,1,5 up 1
sconce 1,1,6 west 4
lamp 5,2,6 up 5
lamp 1,1,7 up 6
lamp 2,1,7 up 2
sconce 7,2,7 south 4
drain 1,1,8 down 1
drain 2,1,8 down 2
sconce 6,2,9 west 4
)";

// La pirámide. A la ida, nadie: solo clavos y prensas. Al coger el ídolo se abren dos paredes de la tercera planta, y hay que salir
// por donde se ha venido, o por el pozo, que está detrás de una pared arriba y de otra abajo.
const char* const kPyramidDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# < > ^ v in a wall: a nail trap, and where it shoots.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# R the idol: the exit opens when someone takes it, and then the clock runs down.
# escape: the seconds to get out with it; without this line, the game works them out.
# K a medikit, H an extra heart, V an armor that takes one hit.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
name: The pyramid
tip: Nobody has been in here for four thousand years, and yet somebody is waiting for you to take the idol. Learn the way out first.
seed: h47
gravity: yes
clever: yes
escape: 65
guard 1: still
guard 2: still
guard 3: still only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |*  |   |   |   | K |   |   |   |
+---+---+---+   +---+---+---+   +---+---+---+
|   >                                   |   |
+---+   +---+---+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |  ^|   |   |   |
+---+   +---+---+---+---+---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |  ^|   |
+---+   +---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+-?-+---+---+---+
|   |                                *  |   |
+---+   +---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |       |   |   |   |   |
+---+   +---+---+---+   +   +---+---+---+---+
|*      |   |   |   |S  |E  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |                                   <   |
+---+   +---+   +---+   +---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |H ^|   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |      ^|   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+
|   |                                   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |                           |   |   |
+---+---+   +---+-&-+---+-&-+---+   +---+---+
|   |   |   |   | 1 |   | 2 |  ^|   |   |   |
+---+---+   +---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |  ^|   |   |   |   |
+---+---+   +---+---+---+   +---+   +---+---+
|   |   |                           |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |    R      ? 3 |   |   |   |
+---+---+---+---+   +   +   +---+---+---+---+
|   |   |   |   |           |   |   |   |   |
+---+---+---+---+   +   +   +---+---+---+---+
|   |   |   |   |           |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS

walls 2
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS

walls 3
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS

walls 4
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSBBBSSSS
SSSSBBBSSSS
SSSSBBBSSSS
SSSSSSSSSSS
SSSSSSSSSSS
SSSSSSSSSSS

lights 1
...........
...........
...........
...........
...........
...........
...........
...........
...........

lights 2
...........
...........
...........
...........
...........
...........
...........
...........
...........

lights 3
-----------
-----------
-----------
-----------
-----------
-----------
-----------
-----------
-----------

lights 4
-----------
-----------
-----------
-----------
-----------
-----------
-----------
-----------
-----------

ceiling 1
...........
...........
...........
...........
...........
...........
...........
...........
...........

ceiling 2
...........
...........
...........
...........
...........
...........
.v.........
....v..v...
...........

ceiling 3
...........
...........
...........
...........
...........
...........
...........
...........
...........

ceiling 4
...........
...........
...........
...........
...........
...........
...........
...........
...........

triggers
take 6,4,4 say Four thousand years of silence have just ended
take 6,4,4 sound 7,1,9 thunder

objects
vase 8,1,1 north 6
vase 2,1,2 north 2
vine 8,1,2 south 4
vine 10,1,2 east 4
vine 5,2,2 north 5
vine 8,2,2 north 2
vase 6,1,3 south 1
vine 5,3,3 north 1
vine 7,3,3 north 5
vase 8,3,3 south 2
vine 2,1,4 west 1
vine 2,2,4 west 3
vine 10,2,4 east 6
vine 3,3,4 east 2
vine 5,3,4 south 6
vase 7,4,4 north 1
vine 10,2,5 east 1
vase 3,3,6 east 3
vase 6,4,6 south 1
vine 4,1,7 north 4
vine 6,1,7 north 6
vine 7,1,7 north 2
vine 10,1,7 east 2
vine 3,3,7 west 4
vase 7,3,7 south 3
vase 9,3,7 south 5
vine 6,2,8 south 2
vine 7,2,8 north 4
vase 9,2,8 south 1
vine 1,1,9 west 2
sconce 4,1,1 north 1
lamp 8,1,1 up 2
sconce 7,1,2 north 3
sconce 4,2,2 north 3
sconce 10,2,2 north 1
sconce 2,1,3 east 2
lamp 6,1,3 up 3
sconce 2,2,3 west 6
lamp 8,2,3 up 3
sconce 3,3,3 west 4
vase 8,3,3 north 2
vase 10,1,4 west 2
lamp 9,3,4 up 4
lamp 10,2,5 up 1
lamp 6,4,5 up 4
lamp 9,1,7 up 3
sconce 10,1,7 north 2
sconce 4,3,7 north 6
lamp 6,1,8 up 1
sconce 4,2,8 north 2
sconce 6,2,8 north 3
sconce 7,2,8 south 2
lamp 9,2,8 up 3
lamp 1,1,9 up 2
puddle 2,1,2 down 2
puddle 3,1,2 down 1
puddle 7,1,2 down 6
puddle 3,2,2 down 2
puddle 4,2,2 down 3
puddle 6,2,2 down 6
puddle 4,2,3 down 6
puddle 8,2,3 down 1
puddle 4,3,3 down 2
puddle 2,1,4 down 2
puddle 2,1,5 down 1
puddle 8,1,7 down 4
puddle 4,2,8 down 2
puddle 10,2,8 down 6

characters
critter 2,1,5
critter 5,3,7
)";

// El reactor. Se vuela por tres anillos, uno encima de otro, alrededor de la salida, que está en el centro. Cada palanca abre una de
// las dos trampillas que la tapan por arriba: una está bajo las cámaras, y la otra, en el gas.
const char* const kReactorDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# levers: the keys that are levers: pulling one opens its door from afar.
# gas: . clean air; g green, y yellow and v violet toxic gas: whoever breathes it without a mask loses hearts.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# w a security camera on the ceiling: it calls every guard if it sees you.
# m a gas mask; if there is gas and no mask in the drawing, you carry it from the start.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
name: The reactor
tip: The exit is the core, behind four windows, and you go in from above. One lever is under the cameras, and the other, in the gas.
seed: h48
gravity: no
clever: yes
levers: a b
guard 1: route 7,3,1 7,3,7 1,3,7 1,3,1
guard 2: route 1,5,7 1,5,1 7,5,1 7,5,7
guard 3: route 7,1,7 7,1,1 1,1,1 1,1,7

floor 1
+---+---+---+---+---+---+---+
|  ^                        |
+   +---+---+   +---+---+   +
|   |   |   |*  |   |   |   |
+   +---+---+---+---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+---+---+---+   +
|     V |   |b  |   |*      |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|                         3^|
+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+
|  ^|   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |  ^|
+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+
|              ^          1^|
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+-=-+---+---+   +
|        S  =E B=          ^|
+   +---+---+-=-+---+---+   +
|   |   |   |m  |   |   |   |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|  ^                     w  |
+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |  ^|
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |  A|   |   |*  |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+
|  ^|   |   |   |   |   |   |
+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+
|                           |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
|    *  |   |   |   | K     |
+   +---+---+---+---+---+   +
|   |   |   |a  |   |   |   |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   |
+   +---+---+   +---+---+   +
| 2                      w  |
+---+---+---+---+---+---+---+

walls 1
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM

walls 2
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM

walls 3
TTTTTTT
TTTTTTT
TTTTTTT
TTTSTTT
TTTTTTT
TTTTTTT
TTTTTTT

walls 4
MMMMMMM
MMMMMMM
MMMMMMM
MMMSMMM
MMMMMMM
MMMMMMM
MMMMMMM

walls 5
MMMMMMM
MMMMMMM
MMMMMMM
MMMSMMM
MMMMMMM
MMMMMMM
MMMMMMM

lights 1
-------
-------
-------
-------
-------
-------
-------

lights 2
-------
-------
-------
-------
-------
-------
-------

lights 3
.......
.......
.......
.......
.......
.......
.......

lights 4
.......
.......
.......
.......
.......
.......
.......

lights 5
.......
.......
.......
.......
.......
.......
.......

gas 1
.......
.......
......y
...g.yy
...g..y
...g..y
.ggggg.

gas 2
.......
.......
.......
.......
.......
.......
.......

gas 3
.......
.......
.......
.......
.......
.......
.......

gas 4
.......
.......
.......
.......
.......
.......
.......

gas 5
.......
.......
.......
.......
.......
.......
.......

sounds
machine 4,3,4 16

objects
barrel 1,1,1 west 1
crate 6,1,1 north 1
crate 7,3,1 north 2
crate 2,5,1 south 3
barrel 3,5,1 north 2
crate 4,5,1 north 4
crate 4,5,2 west 5
crate 1,1,4 west 3
crate 2,1,4 south 6
crate 6,1,4 west 2
crate 7,1,4 east 6
crate 1,3,4 west 1
barrel 1,5,4 west 2
crate 6,5,4 west 1
crate 1,1,5 east 5
crate 7,1,5 west 6
barrel 4,5,5 east 2
crate 4,5,6 west 1
crate 7,1,7 south 5
barrel 2,3,7 north 1
crate 3,5,7 north 6
crate 4,5,7 south 4
sconce 1,1,1 north 4
sconce 4,1,1 north 6
sconce 1,2,1 south 6
lamp 1,3,1 up 8
sconce 3,3,1 north 3
outlet 1,5,1 west 6
outlet 5,5,1 south 1
lamp 1,1,2 up 4
lamp 7,1,2 up 6
sconce 7,3,2 west 2
sconce 1,3,3 east 1
drain 7,5,3 down 4
outlet 2,1,4 east 4
lamp 4,1,4 up 6
sconce 6,1,4 north 6
drain 2,3,4 down 4
lamp 7,4,4 up 1
lamp 4,5,4 up 3
sconce 4,1,5 west 4
sconce 4,3,5 east 1
sconce 4,5,5 north 3
sconce 1,1,6 east 4
lamp 4,3,6 up 9
outlet 7,3,6 east 5
sconce 2,1,7 north 4
sconce 3,1,7 south 4
sconce 5,1,7 north 5
outlet 6,1,7 south 4
sconce 1,3,7 south 1
sconce 2,3,7 south 1
drain 5,3,7 down 1
drain 2,5,7 down 3
lamp 5,5,7 up 8
sconce 7,5,7 south 3
)";

// El castillo. Alrededor hay campo, y el portón solo se abre desde dentro. Por el pozo se pasa bajo el foso a las mazmorras, y de ahí al patio y
// al camino de ronda, donde anda un tirador. La llave de la gran sala está fuera, en el jardín de setos del otro lado del foso.
const char* const kCastleDrawing = R"(mesh-maze 1
name: The castle
tip: The gate is closed. Look for an old well among the trees: the way out is at the top of the highest tower.
seed: h49
gravity: yes
levers: a
clever: yes
shooter 2: route 12,3,4 12,3,7 9,3,8 7,3,8
guard 1: route 7,1,3 6,1,6 12,1,6
hunter 3: route 7,2,4 11,2,4 11,2,5 7,2,5

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   | ^ |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+   +
|   |   |   |   |   |                                       |
+---+---+---+---+---+   +-D-+---+-D-+---+-?-+---+---+---+---+
|   |   |   |   |   |   | P |   | K |   | V | ! |   |   |   |
+---+---+---+---+---+   +---+---+-D-+---+---+   +---+---+---+
|   |   |   |   |   |   |   | *         |   |   |   |   |   |
+---+---+---+---+---+   +---+---+   +---+---+   +---+---+---+
|   |   |   |   |   |             1             |   |   |   |
+---+---+---+---+---+---+---+   +---+   +---+---+---+---+---+
|   |   |   |   |   | O         |   | ^ |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   | *     |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
| b     |       |   |   |   |   |   |   |   |   |   |       |
+   +---+---+   +---+---+---+---+---+---+---+---+---+   +   +
|   |   |       |             * |   | *                     |
+   +   +   +   +   +---+---+---+---+---+---+---+   +---+   +
|   |       |   |   |   |   |   |   |   |   |   |   |   |   |
+   +---+   +   +   +---+---+---+---+---+---+---+   +---+   +
|           |   |   |   |     3           ^ |   |           |
+   +---+---+   +   +---+   +   +   +   +   +---+   +   +---+
|   |               |   |                   |   |       |   |
+   +   +---+---+   +---+-:-+---+-B-+---+-:-+---+   +   +---+
|   |       |   |   |   |                   |   |           |
+   +---+   +   +   +---+   +   +   +   +   +---+   +---+   +
|   |       |   |   |   | ^               W |   |   |   |   |
+---+   +---+   +   +---+---+---+   +---+---+---+   +---+   +
|   |   |       |   |   |   |   |   |   |   |   |           |
+   +   +   +---+   +---+---+---+-A-+---+---+---+   +   +   +
|   |           |               |   |                       |
+   +   +---+   +   +   +   +   +   +   +   +   +   +   +   +
|       |                           |                       |
+   +---+   +---+---+---+---+---+   +   +   +   +   +   +   +
|   |       |                       |                       |
+   +   +---+---+---+---+   +---+   +   +   +---+   +   +   +
|   |     K                   ! |   |       |   |         S |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+-:-+---+---+---+---+---+-:-+---+---+---+
|   |   |   |   |   : ^                       ^ |   |   |   |
+---+---+---+---+---+   +---+---+-=-+---+---+   +---+---+---+
|   |   |   |   |   |   | ^     |     !     |   |   |   |   |
+---+---+---+---+---+   +   +   +   +   +   +   +---+---+---+
|   |   |   |   |   |   |       D         G |   |   |   |   |
+---+---+---+---+---+   +-=-+---+-=-+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   | 2 |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |       |   |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+   +---+---+---+
|   |   |   |   |   : ^           a           ^ |   |   |   |
+---+---+---+---+---+-:-+---+---+---+---+---+-:-+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   | * |   |   |   |   |   | c |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |       : ^ |       |   |   |   |   |
+---+---+---+---+---+---+   +   +-C-+   +   +---+---+---+---+
|   |   |   |   |   |   |                   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   | X |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   | E |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCWCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC

walls 2
FFFFFFFFFFFFFFF
FFFFFFFFCFFFFFF
FFFFFCCCCCCCFFF
FFFFFCCCCCCCFFF
FFFFFCCCCCCCFFF
FFFFFCAAAAACFFF
FFFFFCAAAAACFFF
FFFFFCCCCCCCFFF
FFFFFFFFAFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF

walls 3
AAAAAAAAAAAAAAA
AAAAAAAACAAAAAA
AAAAACAAAAACAAA
AAAAAACCCCCAAAA
AAAAAACCCCCAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAACAAAAACAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAACAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

vaults 1
...............
..............v
.....vvvvvvvvvv
.....vv.v.vv...
.....v.vvv.v...
.....vvvvvvv...
.....vvv.......
......vv.......
...............
...............
...............
...............

vaults 2
...............
...............
...............
......bbbb.....
......bbbbb....
...............
...............
........b......
...............
...............
...............
...............

vaults 3
...............
...............
...............
.......aaaa....
......aaaaa....
...............
...............
...............
...............
...............
...............
...............

lights 1
..............x
..............x
...........xxxx
.....-------...
.....-------...
...............
.....-------...
.....-------...
...............
...............
...............
...............

water 1
...............
...............
...........---.
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 2
...............
....----.----..
....-.......-..
....-.......-..
....-.......-..
....-.......-..
....-.......-..
....-.......-..
....----.----..
...............
...............
...............

sounds
dripping 7,1,7 8
birds 8,2,11 8
birds 2,2,4 8
wind 9,5,4 8

signs
board 15,2,6 north To the castle. Closed from sunset to sunrise

objects
sconce 10,1,3 south 1
sconce 8,1,3 south 2
armor 9,1,3 north 2
banner 7,1,3 north 5
drain 11,1,3 down 1
puddle 9,1,3 down 2
outlet 15,1,2 east 2
crate 7,1,4 west 1
barrel 9,1,4 west 2
lamp 9,1,5 up 1
armor 8,1,5 west 3
barrel 10,1,5 east 2
sconce 6,1,5 west 7
sconce 7,1,6 north 3
sconce 12,1,6 south 1
sconce 10,1,6 north 1
puddle 6,1,6 down 1
barrel 6,1,7 west 1
barrel 7,1,7 south 2
barrel 7,1,8 west 4
crate 8,1,8 south 2
barrel 8,1,8 east 3
banner 8,2,4 north 1
sconce 9,2,4 north 1
banner 10,2,4 north 2
armor 7,2,4 west 1
armor 7,2,5 west 4
armor 11,2,5 east 2
lamp 8,2,5 up 1
lamp 10,2,5 up 1
sconce 8,2,5 south 1
sconce 10,2,5 south 1
sconce 8,2,6 north 1
sconce 10,2,6 north 1
barrel 7,2,6 west 2
crate 8,2,7 south 2
tree 11,2,6 east 1
banner 9,2,8 west 1
sconce 9,2,8 east 1
crate 8,3,3 north 1
barrel 6,3,5 west 2
crate 12,3,6 west 3
barrel 8,3,8 south 1
crate 10,3,8 north 2
picture 8,3,4 north 3
mirror 7,3,4 north 2
lamp 8,3,4 up 2
crate 7,3,5 west 1
banner 8,3,5 south 6
shelf 10,3,4 north 2
banner 11,3,4 north 3
lamp 10,3,4 up 1
sconce 10,3,5 south 1
armor 11,3,5 south 5
armor 11,3,5 east 1
crate 7,4,5 west 1
crate 10,4,5 south 2
barrel 11,4,4 east 1
sconce 9,4,4 north 1
tree 1,2,1 north 4
tree 2,2,1 east 3
tree 3,2,1 north 3
tree 4,2,1 east 2
tree 2,2,2 north 1
tree 3,2,2 north 2
bush 4,2,2 east 6
bush 1,2,3 west 1
bush 3,2,3 east 3
bush 4,2,3 west 3
tree 4,2,4 west 5
tree 14,2,4 north 5
tree 15,2,4 south 4
tree 4,2,5 south 3
tree 1,2,6 west 3
tree 4,2,6 east 1
tree 14,2,6 south 3
tree 15,2,6 east 6
bush 1,2,7 west 6
bush 4,2,7 west 6
bush 3,2,8 north 4
tree 4,2,8 south 6
tree 15,2,8 east 3
tree 1,2,9 east 1
tree 2,2,9 west 4
bush 3,2,9 south 2
tree 15,2,9 east 1
bush 2,2,10 south 2
bush 3,2,10 north 1
tree 4,2,10 south 3
bush 5,2,10 south 1
tree 6,2,10 south 1
bush 8,2,10 south 1
tree 10,2,10 west 1
tree 2,2,11 north 1
tree 3,2,11 south 4
bush 4,2,11 north 6
bush 8,2,11 north 4
bush 10,2,11 west 4
tree 12,2,11 south 1
tree 1,2,12 south 5
tree 2,2,12 west 3
bush 5,2,12 north 6
tree 6,2,12 north 6
tree 8,2,12 south 3
tree 14,2,12 south 4

characters
explorer 12,3,5
explorer 8,4,5
critter 8,1,6
critter 3,2,7
critter 4,2,10
)";

// La aldea. Cada casa da a dos calles y tiene ventanas para mirar antes de salir; por arriba, unas pasarelas van de unas a otras. La llave de la
// iglesia está en una casa del sur, y la palanca que abre la salida, en lo alto del campanario.
const char* const kVillageDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# levers: the keys that are levers: pulling one opens its door from afar.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# W a fountain on a wall: drinking from it gives one heart back, only once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The village
tip: Every house has two doors. Look through the windows before you go out: three guards walk these streets. The gate opens from the bell tower.
seed: h50
gravity: yes
clever: yes
levers: b
guard 1: route 5,1,4 9,1,4 9,1,8 5,1,8
guard 2: route 9,1,8 13,1,8 13,1,5 13,1,8 9,1,8 9,1,4
shooter 3: route 1,1,4 5,1,4 5,1,1

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|E  |       |            *      |                   |
+-B-+---+---+---+   +---+---+---+   +---+---+---+   +
|   D           |   D          ^|   D    *      D   |
+   +   +   +   +   +   +   +   +---+   +   +   +   +
|   =  ^        |   |           |   =K          |   |
+   +---+-D-+-=-+   +---+-D-+-=-+   +---+-=-+-D-+   +
| 3               1  W                          |   |
+   +-=-+-D-+---+   +   +   +   +   +---+---+---+   +
|   |           =                   =       |       |
+   +   +   +   +   +   +   +   +   +   +   +---+   +
|   |    T      D                   A       D  ^|   |
+---+   +   +   +   +   +   +   +   +   +   +---+   +
|   |           =                   =       |*      |
+   +-D-+---+---+   +   +   +   +   +---+---+---+   +
|                                 2                 |
+   +---+-D-+-=-+   +-=-+-D-+-=-+   +---+---+---+   +
|   =           |   |           =   D           |   |
+   +   +   +   +---+   +   +   +   +   +   +   +   +
|   D    P     ^|   |          ^|   |    *      D   |
+   +---+---+---+   +---+-D-+---+---+---+-=-+---+   +
|S                                              |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |*          |   =           |   |   |   |   |   |
+---+   +   +   +---+   +   +   +---+---+---+---+---+
|   |           D   D        !  |   |   |   |   |   |
+---+---+-=-+---+---+---+-D-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |  ^|   |
+---+---+---+---+---+---+---+---+---+---+---+-=-+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+-=-+---+---+---+-D-+---+---+---+---+---+---+
|   |           D   D           |   |   |   |   |   |
+---+   +   +   +---+   +   +   +---+---+---+---+---+
|   |           |   |a          |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+-=-+---+
|   |   |   |   |   |   |   |   |   |   |   |  ^|   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+-:-+---+
|   |   |   |   |   |   |   |   |   |   |   :b  :   |
+---+---+---+---+---+---+---+---+---+---+---+-:-+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFF
FWWWFBBBFWWWF
FWWWFBBBFWWWF
FFFFFFFFFFFFF
FBBBFFFFFSSFF
FBBBFFFFFSSSF
FBBBFFFFFSSFF
FFFFFFFFFFFFF
FBBBFWWWFWWWF
FBBBFWWWFWWWF
FFFFFFFFFFFFF

walls 2
AAAAAAAAAAAAA
AWWWABBBAAAAA
AWWWABBBAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAASA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
ABBBAWWWAAAAA
ABBBAWWWAAAAA
AAAAAAAAAAAAA

walls 3
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAASA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAASA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA

sounds
birds 4,1,4 8
bell 12,4,6 16 sometimes

signs
board 3,1,2 north The gate is opened from the bell tower

triggers
take 12,4,6 sound 12,4,6 bell

objects
hay 10,1,10 south 5
hay 12,1,9 north 2
hay 10,1,9 north 1
hay 1,1,9 west 1
tombstone 12,1,5 down 1
tombstone 12,1,7 down 4
bush 5,1,1 north 3
tree 2,1,1 west 5
tree 3,1,1 east 1
tree 4,1,1 north 2
tree 6,1,1 south 3
tree 8,1,1 east 2
bush 10,1,1 south 1
bush 13,1,1 east 1
shelf 2,1,2 north 5
crate 3,1,2 north 4
tree 5,1,2 west 2
barrel 6,1,2 north 2
tree 9,1,2 west 3
picture 12,1,2 north 5
crate 3,2,2 north 1
barrel 7,2,2 north 6
tree 1,1,3 west 1
picture 6,1,3 west 4
picture 12,1,3 east 2
crate 6,2,3 south 6
tree 1,1,4 west 3
tree 12,1,4 south 6
vine 11,1,5 east 5
tree 12,1,5 north 7
tree 13,1,5 east 1
tree 1,1,6 west 4
mirror 2,1,6 west 5
vase 12,1,6 north 5
bush 13,1,6 east 4
tree 12,1,7 north 6
tree 13,1,7 east 2
tree 1,1,8 west 6
bush 2,1,8 south 6
tree 3,1,8 north 6
bush 10,1,8 south 1
tree 12,1,8 south 5
barrel 7,2,8 north 4
bush 5,1,9 south 6
picture 6,1,9 west 3
picture 11,1,9 north 7
barrel 2,2,9 north 6
crate 5,2,9 north 3
picture 6,2,9 north 8
picture 2,1,10 south 1
crate 3,1,10 south 2
barrel 4,1,10 south 4
crate 6,1,10 west 6
tree 9,1,10 south 5
shelf 12,1,10 south 4
tree 13,1,10 east 1
barrel 2,2,10 west 5
picture 3,2,10 south 13
bush 3,1,11 south 2
tree 4,1,11 north 4
bush 5,1,11 south 3
tree 6,1,11 north 3
tree 7,1,11 south 6
tree 8,1,11 north 3
tree 9,1,11 north 7
tree 12,1,11 south 6
tree 13,1,11 south 5
lamp 10,1,2 up 3
lamp 11,1,2 up 2
lamp 6,2,2 up 2
lamp 7,2,2 up 2
lamp 3,1,3 up 1
lamp 4,1,3 up 4
lamp 6,1,3 up 3
sconce 10,1,3 south 3
lamp 6,2,3 up 1
sconce 8,2,3 south 9
lamp 2,1,5 up 1
drain 4,1,5 down 6
sconce 10,1,5 north 3
outlet 11,1,5 north 2
lamp 3,1,6 up 1
lamp 12,4,6 up 3
lamp 2,1,7 up 3
sconce 2,1,9 north 5
drain 4,1,9 down 4
lamp 11,1,9 up 4
drain 2,2,9 down 3
sconce 8,2,9 north 1
lamp 2,1,10 up 2
lamp 3,1,10 up 1
lamp 7,1,10 up 3
lamp 12,1,10 up 3
lamp 3,2,10 up 9
lamp 7,2,10 up 9
puddle 3,1,1 down 4
puddle 5,1,2 down 6
puddle 7,1,3 down 2
puddle 4,1,4 down 2
puddle 5,1,5 down 6
puddle 10,1,5 down 2
puddle 11,1,5 down 5
puddle 13,1,5 down 6
puddle 6,1,8 down 4
puddle 2,1,10 down 3
puddle 4,1,11 down 5

characters
robot 12,1,6
critter 3,2,9
explorer 3,1,4
robot 1,1,5
critter 7,2,4
)";

// El cementerio, de noche. Arriba, los setos separan las parcelas; abajo, las catacumbas unen sus panteones, y ahí vive una araña. Al coger la
// llave de la capilla se abre una tumba. Hay un atajo secreto para volver.
const char* const kCemeteryDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# fog: . clear, ~ foggy: nobody sees far through it.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The cemetery
tip: The crypts are joined under the ground, and what lives there is afraid of the light. Not all the graves are asleep.
seed: h51
gravity: yes
music: doom
clever: yes
guard 1: route 6,2,6 6,2,9 6,2,6 12,2,6 1,2,6
spider 2: route 8,1,6 11,1,8 9,1,10 6,1,8
guard 3: still

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |          ^|   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+
|   |   |  ^            |   |   |   |   |   |   |
+---+---+---+   +---+   +---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+   +---+-A-+---+---+---+---+
|   |   |   |!  |   |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+---+---+---+
|   |   |   |   |   |         2             |   |
+---+---+---+---+---+   +---+---+---+---+   +---+
|   |                   |   |   |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+   +---+
|   |   |   |*  |   |                      ^|   |
+---+   +---+---+---+---+---+---+   +---+---+---+
|   |  ^|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |        *  |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |            *  =E      =   |        *  |   |
+---+   +   +   +   +   +   +---+   +---+   +---+
|a              |   |       |       |   |       |
+   +   +---+   +   +-=-+-B-+   +   +-D-+   +---+
|       |   |       |       |               | 3 |
+   +   +-D-+   +   +   +   +   +---+   +   +-&-+
|                   |       ?           |       |
+   +---+   +   +---+   +   +   +   +   +   +   +
|               |   |       |                b  |
+---+---+---+---+---+   +   +---+---+---+---+---+
|                     1                         |
+   +   +   +   +   +   +   +   +   +   +   +   +
|                                               |
+---+---+---+---+---+   +   +---+---+---+---+---+
|           |   |   |       |   |               |
+   +   +   +---+   +   +   +---+   +   +   +   +
|       |           |       |           |    *  |
+   +   +   +   +   +   +   +   +   +   +---+   +
|                           |           D   |   |
+   +---+   +---+   +   +   +   +---+   +---+   +
|   |   D           |       |            K      |
+   +---+   +   +---+   +   +   +   +   +   +---+
|               |   |S      |    P          |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS

walls 2
FFFFFCCFFFFF
FFFFFCCFFSFF
FFSFFFFFFFFS
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFSF
FSFFFFFFFFFF
FFFFFFFFFFFF

lights 1
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx

lights 2
xxxxx..xxxxx
xxxxx..xxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx

fog 1
............
............
............
............
............
............
............
............
............
............
............
............

fog 2
.......~..~.
........~..~
.......~~~..
.......~~.~.
~~.~~.~~~~.~
~.~~~~~~..~~
.~.~~.~.~~~~
.~~~.~..~.~~
............
............
............
............

sounds
dripping 7,1,6 8
crickets 4,2,9 8
wind 9,2,3 8
bell 7,2,7 16 sometimes

triggers
take 1,2,2 sound 2,2,4 wind
take 1,2,2 say A cold draft comes out from under the gravestones

objects
sconce 6,2,2 west 1
lamp 7,2,1 up 1
banner 6,2,1 north 4
sconce 2,1,8 west 7
sconce 6,1,5 west 1
puddle 5,1,7 down 2
outlet 6,1,9 east 2
tombstone 1,2,2 down 1
tombstone 1,2,3 down 5
tombstone 1,2,5 down 2
tombstone 1,2,10 down 3
tombstone 1,2,12 down 4
tombstone 2,2,1 down 6
tombstone 2,2,3 down 3
tombstone 2,2,4 down 1
tombstone 2,2,5 down 5
tombstone 2,2,8 down 2
tombstone 2,2,9 down 6
tombstone 2,2,10 down 3
tombstone 2,2,12 down 3
tombstone 3,2,1 down 1
tombstone 3,2,2 down 6
tombstone 3,2,4 down 4
tombstone 3,2,5 down 1
tombstone 3,2,8 down 5
tombstone 3,2,9 down 4
tombstone 3,2,10 down 6
tombstone 3,2,11 down 3
tombstone 3,2,12 down 4
tombstone 4,2,1 down 6
tombstone 4,2,2 down 4
tombstone 4,2,3 down 2
tombstone 4,2,4 down 6
tombstone 4,2,5 down 2
tombstone 4,2,9 down 4
tombstone 4,2,10 down 4
tombstone 4,2,11 down 1
tombstone 5,2,1 down 4
tombstone 5,2,3 down 2
tombstone 5,2,8 down 4
tombstone 5,2,9 down 3
tombstone 5,2,10 down 3
tombstone 5,2,11 down 2
tombstone 8,2,2 down 5
tombstone 8,2,4 down 4
tombstone 8,2,9 down 4
tombstone 8,2,10 down 5
tombstone 8,2,12 down 3
tombstone 9,2,1 down 6
tombstone 9,2,2 down 3
tombstone 9,2,3 down 6
tombstone 9,2,4 down 4
tombstone 9,2,5 down 6
tombstone 9,2,8 down 3
tombstone 9,2,9 down 5
tombstone 9,2,11 down 3
tombstone 9,2,12 down 3
tombstone 10,2,1 down 5
tombstone 10,2,3 down 3
tombstone 10,2,4 down 6
tombstone 10,2,5 down 4
tombstone 10,2,8 down 2
tombstone 10,2,10 down 3
tombstone 10,2,12 down 5
tombstone 11,2,2 down 3
tombstone 11,2,4 down 6
tombstone 11,2,5 down 6
tombstone 11,2,9 down 5
tombstone 11,2,11 down 4
tombstone 11,2,12 down 5
tombstone 12,2,4 down 6
tombstone 12,2,8 down 5
tombstone 12,2,9 down 6
tombstone 12,2,10 down 6
tombstone 12,2,11 down 6
tree 3,2,1 north 7
bush 4,2,1 north 4
banner 7,2,1 north 2
tree 9,2,1 north 6
tree 10,2,1 south 4
bush 11,2,1 east 4
vine 8,1,2 north 3
vine 9,1,2 north 5
tree 3,2,2 south 3
bush 4,2,2 east 4
armor 7,2,2 east 6
tree 9,2,2 east 6
tree 12,2,2 south 3
bush 4,2,3 west 5
tree 7,2,3 east 7
vine 6,1,4 west 6
tree 1,2,4 west 1
bush 6,2,4 west 5
tree 9,2,4 north 3
tree 10,2,4 east 7
bush 12,2,4 east 4
vine 4,1,5 west 2
bush 6,2,5 west 5
bush 10,2,5 south 1
tree 11,2,5 south 2
vase 8,1,6 south 1
tree 1,2,6 north 3
tree 2,2,6 north 6
tree 3,2,6 north 6
tree 5,2,6 north 1
tree 8,2,6 north 3
tree 9,2,6 north 3
tree 10,2,6 north 2
tree 1,2,7 west 7
tree 2,2,7 south 3
tree 5,2,7 south 1
tree 8,2,7 south 1
tree 9,2,7 south 1
bush 10,2,7 south 5
tree 11,2,7 south 1
tree 5,2,8 east 2
tree 7,2,8 east 5
tree 9,2,8 north 7
bush 10,2,8 north 6
tree 11,2,8 north 4
bush 3,2,9 west 1
tree 10,2,9 east 1
tree 12,2,9 east 3
vine 4,1,10 south 2
vase 9,1,10 north 6
tree 2,2,10 south 5
tree 4,2,10 south 3
bush 9,2,10 south 4
tree 12,2,10 east 3
vine 9,1,11 west 1
tree 4,2,11 north 1
bush 8,2,11 west 2
bush 9,2,11 north 1
bush 11,2,11 north 6
bush 8,2,12 west 1
tree 10,2,12 south 5
lamp 8,1,3 up 6
sconce 4,1,4 east 5
sconce 8,1,4 east 6
sconce 4,1,5 south 6
sconce 6,1,5 east 6
outlet 8,1,5 east 5
drain 6,1,6 down 6
outlet 9,1,6 south 4
sconce 3,1,7 north 6
sconce 6,1,7 east 5
drain 11,1,7 down 6
lamp 4,1,10 up 5
lamp 7,1,10 up 4
lamp 8,1,10 up 4
lamp 10,1,10 up 5
lamp 2,2,11 up 4
puddle 6,2,2 down 3
puddle 7,2,2 down 1
puddle 6,1,3 down 1
puddle 4,1,4 down 1
puddle 8,1,5 down 6
puddle 6,1,7 down 3
puddle 10,2,9 down 2
puddle 9,1,11 down 4

characters
critter 6,2,9
critter 3,1,7
critter 10,1,6
critter 3,2,9
)";

// El barranco. Con el puente roto, se baja por las cornisas del oeste hasta el río y se sube por las del este. En cada cornisa de enfrente hay un
// tirador, que solo ve lo que tiene justo delante: para eso están las cuevas.
const char* const kRavineDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The ravine
tip: The bridge is broken: go down one side of the ravine and up the other. The shooters only see you from the ledge right across; step into a cave.
seed: h52
gravity: yes
clever: yes
shooter 1: route 8,3,9 8,3,3
shooter 2: route 8,2,4 8,2,9
guard 3: route 11,2,4 11,2,9 10,3,9 11,3,3 11,3,9 10,2,9

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |           |   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |   |   |   |           |   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |   |   |   |                T ^|   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |K                      |   |   |   |   |   |
+---+---+   +---+---+   +   +   +---+---+---+---+---+
|   |   |   |   |   |           |   |   |   |   |   |
+---+---+   +---+---+   +   +   +---+---+---+---+---+
|   |   |a  |   |   |           |   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |   |   |   |           |   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |   |  ^                |   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+
|   |   |   |   |   |    *      |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |  ^        |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |               |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |           |   |   |   |   |   |   |   |
+---+---+---+   +---+   +---+   +---+---+   +---+---+
|   |   |   |P  |   |   |   |   |   |   |*  |   |   |
+---+---+---+   +---+   +---+   +---+---+   +---+---+
|   |   |   |           |   |       D       |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |   | 2 |   |   | 3 |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |    !      |   |          ^    |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |           |   |          ^    |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |   | 1 |   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |*      |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |       D       |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |       |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+---+   +---+---+
|   |   |               |   |    K          |   |   |
+---+---+   +---+---+---+---+---+---+---+---+---+---+
|   |   |  ^|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |       |   |   |   |   |   |               |   |
+---+   +---+---+   +---+---+---+   +   +   +   +---+
|       |   |    *  |   |   |   |                   |
+   +   +---+   +   +---+---+---+   +   +   +---+   +
|                   |   |   |   |           |   |   |
+---+   +   +   +   +---+---+---+   +   +   +---+   +
|   |               |   |   |   |                   |
+---+   +---+---+   +---+---+---+   +   +---+---+   +
|    S              |   |   |   |                   |
+   +   +   +   +   +---+---+---+   +   +   +-=-+---+
|                       |   |               A    E  |
+   +---+---+   +   +---+---+---+   +   +   +-=-+---+
|                   |   |   |   |                   |
+   +   +   +---+   +---+---+---+   +---+---+---+---+
|V          |   |   |   |   |   |   |   |       |   |
+   +---+   +---+   +---+---+---+   +---+   +   +---+
|   |   |           |   |   |   |                   |
+   +---+-D-+   +   +---+---+---+   +   +   +   +   +
|       |   |       |   |   |   |        *          |
+---+   +---+   +---+---+---+---+   +---+   +   +---+
|   |           |   |   |   |   |   |   |       |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSSSSSSSSS

walls 2
SSSSSSSSSSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSSSSSSSSS

walls 3
SSSSSSSSSSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSAAASSSSS
SSSSSSSSSSSSS

walls 4
FFFFFFFFFFFFF
FFFFFAAAFFFFF
FFFFFAAAFFFFF
FFFFFAAAFFFFF
FFFFFAAAFFFFF
FFFFFAAAFFFWW
FFFFFAAAFFFFF
FFFFFAAAFFFFF
FFFFFAAAFFFFF
FFWFFAAAFFFFF
FFFFFFFFFFFFF

walls 5
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA

lights 1
.............
.............
.............
........--...
..xx-........
..x..........
..x..........
.............
...--........
.............
.............

lights 2
.............
.............
...--........
........---..
...--.....-..
...-......-..
...--...---..
..........-..
...--...---..
.............
.............

lights 3
.............
.............
...--...---..
..........-..
....-.....-..
........---..
....-.....-..
..........-..
..---...---..
..-..........
.............

lights 4
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

lights 5
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 1
.............
.....---.....
.....---.....
......-......
......--.....
......--.....
......--.....
......--.....
......--.....
.....---.....
.............

water 2
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 4
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 5
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

sounds
wind 7,1,6 16
wind 8,4,6 8

objects
sconce 3,3,9 west 1
sconce 4,2,6 west 1
sconce 11,2,7 east 1
sconce 11,3,5 east 1
barrel 4,1,9 west 2
crate 13,4,6 east 3
lamp 3,4,10 up 1
tree 3,4,1 south 5
tree 5,4,1 east 4
tree 12,4,1 east 6
bush 2,4,2 east 2
tree 5,4,2 east 4
tree 12,4,2 south 7
barrel 6,3,3 east 3
crate 8,3,3 north 5
vine 9,3,3 north 3
tree 3,4,3 north 4
tree 5,4,3 east 5
bush 11,4,3 east 3
crate 6,1,4 west 2
vine 9,1,4 north 3
vase 9,2,4 south 1
vine 10,2,4 south 2
crate 6,3,4 west 2
barrel 8,3,4 west 3
bush 2,4,4 west 5
tree 4,4,4 south 6
bush 5,4,4 east 2
bush 11,4,4 south 3
bush 13,4,4 east 5
crate 6,3,5 east 2
barrel 8,3,5 west 1
tree 4,4,5 north 5
tree 5,4,5 east 4
tree 9,4,5 west 2
tree 11,4,5 north 3
tree 13,4,5 south 3
vine 3,1,6 east 1
crate 6,1,6 west 6
crate 6,2,6 west 1
barrel 6,3,6 west 5
vine 10,3,6 south 2
vine 11,3,6 east 4
bush 1,4,6 west 4
barrel 6,2,7 east 6
barrel 8,2,7 west 1
vine 5,3,7 north 1
barrel 6,3,7 east 2
tree 1,4,7 west 1
tree 2,4,7 north 7
tree 3,4,7 north 3
tree 5,4,7 east 2
tree 10,4,7 south 7
tree 11,4,7 south 6
bush 13,4,7 east 2
crate 6,1,8 west 4
crate 6,3,8 east 2
tree 1,4,8 west 3
vase 10,2,9 south 4
vase 11,2,9 south 2
vine 11,3,9 south 5
bush 3,4,9 west 3
tree 4,4,9 north 1
tree 9,4,9 west 4
bush 13,4,9 east 1
tree 1,4,10 west 1
tree 2,4,10 east 7
tree 4,4,10 west 5
bush 9,4,11 west 2
tree 11,4,11 west 5
sconce 11,2,4 east 5
lamp 4,1,5 up 4
sconce 4,2,5 north 6
outlet 5,2,5 south 5
lamp 11,2,5 up 5
lamp 11,3,5 up 6
lamp 11,2,6 up 4
sconce 3,1,7 south 4
sconce 4,2,7 south 6
sconce 5,2,7 north 4
lamp 5,2,9 up 4
sconce 11,3,9 east 4
puddle 10,4,1 down 6
puddle 11,4,1 down 2
puddle 11,3,4 down 1
puddle 4,4,4 down 2
puddle 5,2,5 down 5
puddle 6,2,5 down 5
puddle 3,1,7 down 6
puddle 5,2,7 down 3
puddle 11,2,8 down 1
puddle 4,3,9 down 5
puddle 11,3,9 down 6
puddle 2,4,11 down 4

characters
robot 9,3,6
critter 4,4,3
explorer 13,4,9
robot 11,3,6
critter 5,4,6
explorer 3,4,3
)";

// El monasterio. Dos vigilantes dan vueltas al claustro, siempre uno enfrente del otro, y se va entre los dos. La llave de la biblioteca está en una
// celda, y la de la iglesia, en el cuarto del abad, al que se llega por la terraza.
const char* const kMonasteryDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# W a fountain on a wall: drinking from it gives one heart back, only once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The monastery
tip: Two guards walk around the cloister, always one across from the other. Walk between them, at their pace, and wait in the cells.
seed: h53
gravity: yes
clever: yes
guard 1: route 3,1,3 9,1,3 9,1,9 3,1,9
guard 2: route 9,1,9 3,1,9 3,1,3 9,1,3
guard 3: route 9,2,3 9,2,9 3,2,9 3,2,3

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |E                                 ^|   |   |
+---+   +   +   +   +   +   +   +   +   +---+---+
|   |                                   |   |   |
+---+---+---+---+---+-B-+---+---+---+---+---+---+
|V      D 1                         |   |      ^|
+   +---+   +-:-+-:-+   +-:-+-:-+   +   +   +   +
|   |   |   :                   :   |           |
+---+---+   +   +---+   +---+   +   +   +   +   +
|P      D   :   |   |   |   |   :   |           |
+---+---+   +   +---+   +---+   +   +---+---+   +
|   |   |            *              |           |
+---+---+   +   +---+   +---+   +   +   +   +   +
|       D   :   |   |   |   |   :   |        *  |
+   +---+   +   +---+   +---+   +   +   +---+---+
|*  |   |   :                   :   A           |
+-?-+---+   +-:-+-:-+   +-:-+-:-+   +   +   +   +
|a      D                         2 |           |
+---+---+---+-D-+---+---+---+-D-+---+---+---+---+
|   |   |                           |   |   |   |
+   +   +   +   +   +   +   +   +   +   +   +   +
|       |W                       T  |           |
+   +   +---+-=-+---+-D-+---+-=-+---+   +   +   +
|                                               |
+---+   +---+---+   +   +---+   +---+   +   +---+
|   |                S          |   |       |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |  ^|   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|b      =                         3 |!          |
+   +   +   +---+---+---+---+---+   +   +   +   +
|       D   |   |   |   |   |   |   =           |
+   +   +   +---+---+---+---+---+   +   +---+---+
|       |   |   |   |   |   |   |   |           |
+   +   +   +---+---+---+---+---+   +   +   +   +
|       =   |   |   |   |   |   |   =           |
+---+---+   +---+---+---+---+---+   +   +   +   +
|   |   |   |   |   |   |   |   |   |           |
+---+---+   +---+---+---+---+---+   +---+---+   +
|   |   |   |   |   |   |   |   |   D           |
+---+---+   +---+---+---+---+---+   +   +   +   +
|   |   |                           |*          |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |  ^|   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   :*  :   |   |
+---+---+---+---+---+---+---+---+---+-:-+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FSSSSSSSSSFF
FSSSSSSSSSFF
WWSSSSSSSWWW
WWSFFFFFSWWW
WWSFFFFFSWWW
WWSFFFFFSWWW
WWSFFFFFSWWW
WWSFFFFFSWWW
WWSSSSSSSWWW
FFSSSSSSSFFF
FFSSSSSSSFFF
FFFFFFFFFFFF
FFFFFFFFFFFF

walls 2
AAAAAAAAASAA
AAAAAAAAAAAA
WWAAAAAAAWWW
WWAAAAAAAWWW
WWAAAAAAAWWW
WWAAAAAAAWWW
AAAAAAAAAWWW
AAAAAAAAAWWW
AAAAAAAAAWWW
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 3
AAAAAAAAASAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 4
AAAAAAAAASAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

vaults 1
.vvvvvvvv...
.vvvvvvvvv..
bbaaaaaaabb.
b.a.....abbb
bba.....abbb
..a.....abbb
bba.....abbb
b.a.....abbb
bbaaaaaaabbb
..vvvvvvv...
..vvvvvvv...
............
............

vaults 2
............
............
bb.......bbb
bb.......bbb
bb.......bbb
bb.......bbb
.........bbb
.........bbb
.........bbb
............
............
............
............

sounds
birds 6,1,7 8
bell 10,4,1 16 sometimes

signs
plaque 6,1,10 north Silence. In the cloister we walk slowly

triggers
take 1,2,3 sound 10,4,1 bell

objects
shelf 11,1,5 south 2
shelf 11,1,6 north 3
shelf 12,2,4 south 4
shelf 11,2,5 north 5
shelf 11,2,7 south 1
hay 11,1,10 north 5
vase 3,1,1 north 1
vine 5,1,1 north 3
barrel 6,1,1 north 6
barrel 9,1,1 north 4
vase 10,1,1 north 1
vine 4,1,2 south 3
barrel 7,1,2 south 3
vine 8,1,2 south 5
vine 9,1,2 south 1
shelf 1,1,3 north 5
vine 3,1,3 north 2
crate 4,2,3 south 4
crate 7,2,3 south 1
picture 11,2,3 north 5
bush 7,1,4 south 1
mirror 12,1,4 east 4
shelf 1,2,4 west 4
crate 3,2,4 east 5
mirror 1,1,5 west 4
crate 10,1,5 west 3
shelf 12,1,5 east 5
shelf 1,2,5 west 6
barrel 3,2,5 west 2
tree 7,1,6 north 1
vine 9,1,6 east 4
crate 12,1,6 east 5
shelf 12,2,6 east 2
shelf 10,2,7 west 6
crate 11,1,8 north 3
crate 3,2,8 west 1
crate 9,2,8 west 2
shelf 10,2,8 north 2
crate 12,2,8 east 1
shelf 2,1,9 south 5
barrel 3,1,9 south 3
shelf 10,1,9 south 5
picture 11,1,9 south 7
crate 4,2,9 south 1
crate 6,2,9 north 2
shelf 11,2,9 south 2
bush 1,1,10 east 4
vine 5,1,10 north 2
vase 6,1,10 north 6
tree 11,1,10 east 5
vine 5,1,11 south 1
vine 9,1,11 south 5
bush 10,1,11 west 6
bush 12,1,11 east 4
bush 1,1,12 west 4
bush 5,1,12 north 2
tree 5,1,13 south 5
lamp 4,1,1 up 2
lamp 7,1,1 up 1
sconce 3,1,2 south 1
sconce 5,1,2 south 3
sconce 10,1,2 south 1
drain 7,1,3 down 2
sconce 8,1,3 north 1
lamp 9,1,3 up 1
lamp 1,2,3 up 1
sconce 1,1,4 south 9
outlet 9,1,4 east 5
sconce 11,2,4 south 3
sconce 2,1,5 north 1
lamp 11,1,5 up 2
lamp 2,2,5 up 1
sconce 1,2,6 south 4
lamp 2,2,6 up 4
sconce 10,1,7 west 3
lamp 12,1,7 up 9
sconce 3,1,8 west 3
lamp 10,1,8 up 1
lamp 3,1,9 up 2
lamp 6,1,9 up 2
lamp 9,1,9 up 1
lamp 12,1,9 up 7
outlet 3,1,10 west 3
drain 4,1,10 down 1
sconce 7,1,10 north 1
lamp 8,1,10 up 2
lamp 9,1,10 up 3
drain 6,1,11 down 2
lamp 7,1,11 up 2
puddle 5,1,1 down 5
puddle 3,1,5 down 1
puddle 3,1,6 down 2
puddle 3,1,9 down 4
puddle 6,1,9 down 3
puddle 10,1,10 down 4

characters
critter 6,1,3
explorer 7,1,12
robot 12,1,4
critter 12,1,6
explorer 5,1,3
robot 12,2,6
)";

// El torneo. Al coger cada arma se abre la puerta de un rival, y el último es un coloso, que cierra la salida hasta que cae. Los parapetos sirven
// para cubrirse, y en las tiendas hay de todo. El público no se mete.
const char* const kTournamentDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# boss 1: like guard 1, but much tougher. The exit is closed until it falls.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# X an axe, Z a plasma rifle, J a rocket launcher. The ammunition is for these too, and a rocket brings down cracked walls.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The tournament
tip: Every weapon in the ring has a rival: when you take it, a gate opens. The last one is the champion, and nobody leaves until it falls.
seed: h54
gravity: yes
clever: yes
guard 1: still
shooter 2: still
boss 3: still

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |*  |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|    *      |   |   |   |   | 1 |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+-&-+---+---+---+---+---+---+---+
|!  D   DK  |!       P                       J  |   |   |   |
+---+   +---+   +   +---+   +   +   +---+   +   +---+---+---+
|           |       |   |           |   |       |   |   |   |
+   +   +   +   +   +---+   +   +   +---+   +   +---+---+---+
|S          D                                   & 3  *  |   |
+   +   +   +   +   +---+   +   +   +---+   +   +---+---+---+
|           |       |   |           |   |       |   |   |   |
+---+   +---+   +   +---+   +   +   +---+   +   +---+---+---+
|V  D   DK  |!                       G          D    E  |   |
+---+   +---+---+---+---+---+-&-+---+---+---+---+---+---+---+
|    *      |   |   |   |   | 2 |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |*  |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |                                   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |                                   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |                                   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |           |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |           |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |                                   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFFFF
FFFWWWWCWWWWFFF
FFFWWWWCWWWWFFF
BFWFFFFFFFFFFFF
FFFFFCFFFCFFCCC
FFFFFFFFFFFFCCC
FFFFFCFFFCFFCCC
WFBFFFFFFFFFCCF
FFFWWWWCWWWWFFF
FFFWWWWCWWWWFFF
FFFFFFFFFFFFFFF

walls 2
AAAAAAAAAAAAAAA
AAAWWWWWWWWWAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAACCC
AAAAAAAAAAAACCC
AAAAAAAAAAAACCC
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAWWWWWWWWWAAA
AAAAAAAAAAAAAAA

walls 3
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

objects
hay 1,1,5 west 2
hay 3,1,9 south 5
banner 5,1,4 north 1
banner 7,1,4 north 2
banner 9,1,4 north 3
banner 11,1,4 north 4
banner 5,1,8 south 5
banner 7,1,8 south 6
banner 9,1,8 south 1
banner 11,1,8 south 2
banner 12,1,5 east 6
banner 12,1,7 east 6
banner 6,1,6 north 1
banner 6,1,6 south 4
banner 10,1,6 north 2
banner 10,1,6 south 5
barrel 4,3,2 west 1
crate 9,3,2 north 6
barrel 12,3,2 south 1
tree 1,1,3 west 3
tree 2,1,3 north 1
barrel 8,1,3 east 6
crate 8,2,3 north 3
barrel 10,2,3 north 6
crate 11,2,3 south 5
crate 12,2,3 south 4
crate 1,1,4 north 5
tree 6,1,4 south 3
tree 1,1,5 north 6
tree 4,1,5 west 7
tree 5,1,5 east 4
bush 9,1,5 east 1
bush 11,1,5 west 5
crate 14,3,5 south 3
armor 14,1,6 south 3
barrel 13,3,6 east 1
barrel 15,3,6 east 3
bush 5,1,7 east 2
bush 7,1,7 west 5
tree 11,1,7 west 3
crate 14,3,7 north 2
crate 15,3,7 south 3
shelf 1,1,8 west 2
crate 3,1,8 south 3
bush 10,1,8 north 2
tree 12,1,8 south 6
tree 1,1,9 north 1
tree 3,1,9 east 4
barrel 4,2,9 north 3
barrel 12,2,9 south 6
banner 8,1,10 south 1
barrel 4,3,10 north 1
crate 6,3,10 south 5
barrel 8,3,10 south 5
crate 10,3,10 north 4
barrel 11,3,10 north 3
crate 12,3,10 east 1
outlet 8,1,2 north 1
lamp 8,1,3 up 3
lamp 1,1,4 up 3
lamp 3,1,8 up 3
sconce 8,1,10 west 7
puddle 8,1,2 down 5
puddle 8,3,2 down 2
puddle 12,1,5 down 3
puddle 8,1,7 down 3
puddle 9,2,9 down 1

characters
explorer 5,2,3
explorer 7,2,3
explorer 11,2,3
explorer 4,2,9
explorer 6,2,9
explorer 10,2,9
explorer 6,3,2
explorer 9,3,2
explorer 12,3,2
explorer 5,3,10
explorer 8,3,10
explorer 11,3,10
)";

// El puerto. La planta 1 es el fondo del mar, y la 3, el muelle y las cubiertas. La llave del camarote está en la cubierta de un barco hundido, a la
// que solo se sube por dentro, buceando. Al galeón se pasa por el puente de la grúa, que se abre con una palanca desde la comandancia.
const char* const kHarborDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# levers: the keys that are levers: pulling one opens its door from afar.
# L like ^, but with a lift instead of a ladder. It needs floor under it.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# ramps: the same as the stairs, but smooth: which way they go up from that cell, and the cell above has no floor.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle, snow or space: what the fields and the landscape are like. Without it, meadow.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
name: The harbor
tip: The key is on the deck of the wreck, and the only way to it is under the water. To board the galleon, the crane has to be opened first.
seed: h55
gravity: yes
land: coast
clever: yes
levers: a
guard 1: route 2,3,9 15,3,9
shooter 2: route 8,3,2 8,3,5
guard 3: route 14,4,11 12,4,11 12,4,10 15,4,10

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|                               |                               |
+   +   +---+   +   +   +---+-=-+---+   +   +   +   +   +   +   +
|               |  ^    |           |   |                    *  |
+   +---+   +   +   +   +   +   +   +   +   +   +---+---+   +   +
|                       =           |      ^|   |H      |       |
+---+---+---+---+   +   +   +   +   +   +   +   +   +   +   +   +
|   |   |   |           |           =           =       |   |   |
+   +   +   +   +---+   +---+---+   +   +   +   +   +   +   +   +
|   |   |           |   |          ^|   |       |       |       |
+   +   +   +   +   +   +   +   +   +   +   +---+   +   +   +   +
|   |  ^    |           =           |           |  ^    =       |
+   +   +---+---+   +   +   +   +   +   +   +   +   +   +   +   +
|   |    *  |       |   |    *      |           |       |       |
+   +---+---+   +   +   +---+---+---+   +   +   +---+---+   +   +
|                                                               |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   :       |   :   |   |   |   |   |   |   |
+---+---+---+---+   +---+   +   +   +---+---+---+---+---+---+---+
|   |   |   |   |  ^|   :       |   :   |   |   |       |   |   |
+---+---+---+---+---+---+   +   +   +---+   +---+   +   +---+---+
|   |b      |   |   |   |  ^        |   |  ^|   :      ^|   |   |
+---+   +   +---+---+---+   +   +   +---+---+---+   +   +---+---+
|   |       |   |   |   :           :   |   |   |   |   :   |   |
+---+   +   +---+---+---+---+---+   +---+---+---+   +   +---+---+
|   |       |   |   |   |           |   |   |   |   |   |   |   |
+---+   +   +---+---+---+   +   +   +---+---+---+   +   +---+---+
|   |       |   |   |   |!          |   |   |   |    *  |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |     2     |   |   |   |    K  |   |   |
+---+---+---+---+   +---+   +   +   +---+---+---+   +   +---+---+
|   |   |   |   |   |   |           |   |   |   |       |   |   |
+---+---+---+---+   +---+   +   +   +---+   +---+   +   +---+---+
|   |   |   |   |   |   |          ^|   |   |   |       |   |   |
+---+---+---+---+   +---+---+-B-+---+---+   +---+   +   +---+---+
|   |   |   |   |   |   =           |   |               |   |   |
+---+---+---+---+   +---+   +   +   +---+   +---+   +   +---+---+
|   |   |   |   |   |   |        E  =   |   |   |       |   |   |
+---+---+---+---+   +---+---+-=-+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+---+
|                     1                                         |
+   +   +-=-+-D-+---+-=-+   +---+   +   +   +-=-+-D-+---+-=-+   +
|       |  ^        |   |      L|           |               |   |
+   +   +   +---+   +   +   +---+   +   +   +---+   +---+   +   +
|   |   |            P  |   |   |           |  ^ V          |   |
+   +   +-=-+---+-D-+---+   +---+   +   +   +---+---+-D-+---+   +
|S                                   T                          |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-D-+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   :   :   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-A-+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   :   :   |   |   |   |   |   |   |   |
+---+---+---+---+-=-+---+---+   +---+---+---+-=-+---+-=-+---+---+
|   |   |               D       |   |   |   |            a  |   |
+---+---+   +   +---+   +---+---+---+---+---+   +---+---+   +---+
|   |   =    !  |    *  |   |   |   |   |   |         3     =   |
+---+---+---+---+---+---+---+---+---+---+---+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFFFFF
FFFFFFWWWFFFFFFF
FFFFFFWWWFFFWWFF
FWWFFFWWWFFFWWFF
FWWFFFWWWFFFWWFF
FWWFFFWWWFFFWWFF
FWWFFFWWWFFFWWFF
FFFFFFFFFFFFFFFF
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS

walls 2
AAAAAAAAAAAAAAAA
AAAAAAWWWAAAAAAA
AAAAAAWWWAAAWWAA
AAAAWAWWWAAAWWAA
AAAAWAWWWAWAWWAA
AAAAWAWWWAWWWWAA
AAAAWAWWWAWAWWAA
AAAAWAAAAAWAAAAA
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSS

walls 3
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAWWWAAAAAAA
AAAAAAWWWAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AABBBBAAAAASSSSA
AABBBBAAAAASSSSA
FFFFFFFFFFFFFFFF

walls 4
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAWAAAAAAAA
AAAAAAAWAAAAAAAA
AABBBBAAAAASSSSA
AABBBBAAAAASSSSA
AAAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA

lights 1
................
......---.......
......---...--..
......---...--..
......---...--..
......---...--..
......---...--..
................
................
................
................
................

lights 2
................
......---.......
......---...--..
......---...--..
......---...--..
......---...--..
......---...--..
................
................
................
................
................

lights 3
................
................
................
................
................
................
................
................
................
................
................
................

lights 4
................
................
................
................
................
................
................
................
................
................
................
................

lights 5
................
................
................
................
................
................
................
................
................
................
................
................

water 1
~~~~~~~~~~~~~~~~
~~~~~~...~~~~~~~
~~~~~~...~~~..~~
~~~~~~...~~~..~~
~~~~~~...~~~..~~
~~~~~~...~~~..~~
~~~~~~...~~~..~~
~~~~~~~~~~~~~~~~
................
................
................
................

water 2
................
................
................
................
................
................
................
................
................
................
................
................

water 3
................
................
................
................
................
................
................
................
................
................
................
................

water 4
................
................
................
................
................
................
................
................
................
................
................
................

water 5
................
................
................
................
................
................
................
................
................
................
................
................

ramps 2
................
................
....v...........
..........v.....
................
................
................
................
................
................
................
................

sounds
waves 10,1,7 16
waves 8,3,10 8
bell 8,4,7 8 sometimes

signs
board 8,4,6 north Captain's cabin. Knock before you come in

objects
prow 8,2,2 north 6
prow 13,2,3 north 2
mast 8,3,3 down 1
mast 8,4,7 down 5
mast 13,3,5 down 3
mast 3,2,5 down 4
crate 7,3,11 west 2
crate 10,3,9 north 4
barrel 12,3,9 north 1
barrel 5,3,6 west 3
crate 9,1,2 east 1
crate 9,2,2 north 1
barrel 8,3,2 north 5
crate 9,1,3 east 6
barrel 7,3,3 west 5
crate 9,3,3 east 6
picture 8,1,4 south 6
shelf 14,1,4 east 6
mirror 9,2,4 east 1
barrel 9,3,4 east 1
barrel 13,3,4 west 4
crate 2,2,5 west 5
shelf 13,2,5 west 5
barrel 7,3,5 west 3
crate 9,3,5 south 1
crate 13,3,5 west 1
barrel 14,3,5 east 3
shelf 9,1,6 east 2
crate 13,1,6 west 6
crate 3,2,6 east 1
shelf 7,2,6 north 1
barrel 12,3,6 south 6
crate 7,4,6 north 2
barrel 8,4,6 north 3
shelf 7,1,7 south 5
shelf 8,1,7 south 3
crate 9,1,7 south 3
crate 14,1,7 south 4
barrel 3,2,7 south 2
crate 8,2,7 south 4
shelf 14,2,7 south 5
shelf 7,3,7 south 1
barrel 11,3,7 west 2
barrel 13,3,7 west 6
barrel 11,3,8 west 2
barrel 2,3,9 north 5
barrel 4,3,9 north 2
barrel 9,3,9 north 1
crate 1,3,10 west 6
crate 2,3,10 east 6
barrel 4,3,10 south 4
barrel 5,3,10 east 1
crate 8,3,10 north 3
barrel 11,3,10 east 3
vine 15,3,10 east 3
barrel 4,4,10 north 5
barrel 6,4,10 north 2
barrel 13,4,10 north 1
barrel 15,4,10 east 1
mirror 6,3,11 east 1
tree 2,3,12 south 4
bush 4,3,12 north 3
tree 7,3,12 south 8
tree 10,3,12 south 8
tree 11,3,12 south 3
bush 14,3,12 south 2
bush 16,3,12 south 4
lamp 13,2,3 up 4
lamp 8,2,4 up 6
lamp 9,2,4 up 5
sconce 7,1,5 north 4
sconce 8,2,5 south 4
sconce 13,2,5 east 4
lamp 14,2,5 up 6
lamp 7,1,6 up 5
sconce 8,2,6 north 5
lamp 8,3,6 up 3
sconce 13,2,7 south 4
sconce 7,3,7 west 4
sconce 3,3,10 west 1
lamp 5,3,10 up 1
lamp 6,3,10 up 1
lamp 12,3,10 up 2
lamp 13,3,10 up 6
lamp 14,3,10 up 5
sconce 15,4,10 north 3
drain 6,3,11 down 2
sconce 12,3,11 west 8
lamp 3,4,11 up 6
drain 4,4,11 down 2
lamp 6,4,11 up 2
puddle 7,3,2 down 4
puddle 2,2,5 down 6
puddle 5,3,6 down 2
puddle 8,4,6 down 1
puddle 11,3,7 down 3
puddle 10,3,9 down 5
puddle 11,3,9 down 2
puddle 13,3,9 down 5
puddle 4,3,11 down 2
puddle 15,3,11 down 3
puddle 6,4,11 down 2
puddle 4,3,12 down 1

characters
critter 11,3,5
explorer 15,4,11
robot 7,3,2
critter 14,1,7
explorer 8,3,2
robot 4,4,10
critter 2,3,10
explorer 13,2,4
robot 7,2,3
)";

// El molino. En la granja está la llave del molino; arriba del todo, pasando por debajo de las muelas, la palanca que abre el maizal. Desde allí se
// ve por dónde se va a la salida y por dónde andan los dos que hay dentro. Al corral lo vigila un tirador desde el pajar.
const char* const kMillDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# levers: the keys that are levers: pulling one opens its door from afar.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# W a fountain on a wall: drinking from it gives one heart back, only once.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The mill
tip: From the top of the mill you can see the whole cornfield: learn the way to the exit before you go down. And mind the millstones.
seed: h56
gravity: yes
land: farm
clever: yes
levers: b
shooter 1: route 5,2,10 5,2,9
hunter 2: route 14,1,9 14,1,12 17,1,12 17,1,8
hunter 3: route 15,1,3 12,1,3 12,1,6 16,1,6

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |                       |   |T  |   |            *  |        E  |
+---+---+---+---+---+   +   +---+   +---+---+   +---+   +   +---+   +
|*  |  ^    |K      D               |   |       |   |           |   |
+   +   +   +   +   +   +---+---+---+---+   +---+   +---+---+   +   +
|   =               =       |   |   |   |   |             3 |   |   |
+   +-=-+-D-+-=-+---+---+   +---+   +---+   +---+---+   +---+   +   +
|                           |       |   |           |       |       |
+   +   +   +   +   +   +---+---+---+---+   +   +   +---+   +   +   +
|                   |   |          ^|   |       |       |       |   |
+---+---+---+---+   +   +   +   +   +---+   +   +---+   +   +---+   +
|   |       |   |       =           |   |    V                      |
+---+   +   +---+---+   +---+   +---+---+   +   +---+---+---+---+   +
|       |            W  |           |   |   |   |           |       |
+   +   +   +   +   +   +---+-A-+---+---+   +---+   +---+   +   +---+
|                                   |   |       |   |       |       |
+   +-D-+---+-=-+---+   +   +   +   +---+   +   +   +   +---+---+---+
|   |       |       =               |   |   |   |   | 2             |
+   +   +   +   +   +   +---+---+---+---+   +   +   +   +   +---+   +
|   |               D       |   |   |   |       |   |       |    *  |
+   +   +---+---+   +   +   +---+---+---+   +   +   +   +---+   +   +
|   |  ^         P  |               |   |   |       |           |   |
+   +---+-=-+---+---+   +---+   +   +   +---+   +   +   +   +---+---+
|S          |           |   |           B   |           |           |
+---+   +   +   +---+---+---+   +   +   +   +---+---+---+---+---+   +
|   |                               |   |                           |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |       |    a  |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +---+---+---+---+---+---+---+---+---+---+---+---+
|   |               =   |   |   |   |   |   |   |   |   |   |   |   |
+---+-=-+---+-=-+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-=-+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +   +---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |  ^        =   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |    *  |     1 :   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +   +   +   +---+---+---+---+---+---+---+---+---+---+---+---+
|   |        !      :   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   =*         ^|   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           =   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-:-+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |           :   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+---+
|   |   |   |   |   |   :           :   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |        b  :   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+-:-+---+-:-+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFFFFFF
FBBBBFFFFFFFFFFFF
FBBBBFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF
FFFFFFSSSFFFFFFFF
FFFFFFSSSFFFFFFFF
FFFFFFSSSFFFFFFFF
FFFFFFFFFFFFFFFFF
FWWWWFFFFFFFFFFFF
FWWWWFFFFFFFFFFFF
FWWWWFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF

walls 2
AAAAAAAAAAAAAAAAA
ABBBBAAAAAAAAAAAA
ABBBBAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAAAAAAAAAAAAA
AWWWWAAAAAAAAAAAA
AWWWWAAAAAAAAAAAA
AWWWWAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

walls 3
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAASSSAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

lights 1
.................
.................
.................
.................
.................
.................
.................
.................
..-..............
..-..............
.--..............
.................
.................

lights 2
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

lights 3
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

lights 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

lights 5
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

ceiling 1
.................
.................
.................
.................
.................
.......v.........
.................
.................
.................
.................
.................
.................
.................

ceiling 2
.................
.................
.................
.................
.................
.......v.........
.................
.................
.................
.................
.................
.................
.................

ceiling 3
.................
.................
.................
.................
.................
.......v.........
.................
.................
.................
.................
.................
.................
.................

ceiling 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

ceiling 5
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

sounds
birds 12,1,7 8
crickets 16,1,2 8
machine 7,2,7 8

signs
board 3,1,12 east Private field. Mind the scarecrows

objects
sails 8,4,7 south 1
hay 4,2,9 north 3
hay 5,1,9 north 5
hay 6,1,11 west 1
hay 1,1,10 east 4
barrel 9,1,7 east 2
crate 7,1,5 north 1
bush 3,1,1 north 3
bush 5,1,1 north 4
bush 9,1,1 east 1
bush 11,1,1 north 6
bush 12,1,1 north 1
tree 1,1,2 east 5
barrel 2,1,2 west 2
crate 5,1,2 north 1
tree 7,1,2 south 5
tree 8,1,2 south 7
bush 9,1,2 south 4
bush 11,1,2 north 4
tree 12,1,2 south 6
tree 13,1,2 east 1
crate 3,2,2 east 3
mirror 4,2,2 west 3
crate 5,2,2 east 3
bush 9,1,3 north 2
tree 12,1,3 north 7
bush 13,1,3 south 1
bush 14,1,3 north 3
tree 15,1,3 south 6
bush 16,1,3 east 4
bush 17,1,3 west 5
mirror 2,2,3 west 3
tree 1,1,4 west 5
bush 6,1,4 north 2
bush 7,1,4 south 2
tree 8,1,4 west 2
bush 11,1,4 west 6
tree 12,1,4 north 7
bush 14,1,4 west 1
tree 16,1,4 west 5
tree 4,1,5 south 1
tree 5,1,5 east 1
vine 8,1,5 north 3
barrel 9,1,5 north 6
tree 12,1,5 east 2
tree 14,1,5 east 1
tree 15,1,5 west 7
vase 7,2,5 north 6
vine 8,3,5 north 5
barrel 9,3,5 north 5
tree 3,1,6 east 6
tree 5,1,6 west 5
vine 9,1,6 south 3
tree 11,1,6 west 2
tree 14,1,6 south 6
tree 15,1,6 south 6
tree 16,1,6 south 7
vine 9,2,6 east 1
vine 9,3,6 east 2
bush 1,1,7 north 3
tree 2,1,7 east 5
bush 3,1,7 west 5
tree 12,1,7 south 1
vase 8,3,7 south 3
vase 9,3,7 south 4
bush 1,1,8 west 6
bush 3,1,8 south 1
tree 5,1,8 south 1
tree 11,1,8 west 2
tree 12,1,8 east 7
tree 13,1,8 west 7
tree 16,1,8 west 1
bush 17,1,8 south 5
mirror 2,1,9 west 5
bush 9,1,9 south 5
tree 11,1,9 west 5
tree 12,1,9 west 5
tree 14,1,9 west 7
tree 15,1,9 north 6
shelf 2,1,10 west 6
shelf 4,1,10 south 1
tree 11,1,10 west 7
tree 12,1,10 east 6
shelf 2,2,10 west 6
picture 4,2,10 south 8
crate 5,2,10 south 2
shelf 5,1,11 east 4
bush 8,1,11 north 6
tree 10,1,11 east 6
bush 15,1,11 north 4
tree 16,1,11 south 2
bush 17,1,11 west 1
tree 4,1,12 north 6
bush 5,1,12 north 4
bush 8,1,12 west 1
tree 11,1,12 east 5
bush 13,1,12 south 4
bush 14,1,12 south 3
tree 4,1,13 south 6
tree 5,1,13 north 7
tree 8,1,13 south 1
bush 10,1,13 south 4
tree 11,1,13 west 5
tree 17,1,13 south 5
sconce 2,1,2 north 2
lamp 3,2,2 up 2
sconce 5,1,3 south 2
sconce 5,2,3 south 9
outlet 7,1,5 west 2
lamp 7,2,5 up 3
lamp 9,2,5 up 1
lamp 7,3,5 up 1
sconce 7,4,5 north 8
lamp 9,4,5 up 5
sconce 7,2,6 west 9
lamp 9,3,6 up 8
lamp 8,4,6 up 3
lamp 7,1,7 up 6
lamp 9,1,7 up 2
lamp 9,2,7 up 1
lamp 8,4,7 up 9
lamp 2,1,9 up 3
lamp 5,2,9 up 3
lamp 4,1,10 up 9
lamp 5,1,10 up 7
lamp 3,1,11 up 6
puddle 13,1,1 down 2
puddle 12,1,2 down 3
puddle 5,1,3 down 6
puddle 6,1,3 down 2
puddle 15,1,4 down 4
puddle 16,1,4 down 2
puddle 2,1,5 down 5
puddle 7,1,5 down 6
puddle 13,1,5 down 6
puddle 15,1,5 down 6
puddle 7,1,6 down 2
puddle 8,1,12 down 5
puddle 3,1,13 down 3

characters
critter 1,1,8
critter 3,1,5
critter 6,1,13
explorer 4,2,3
)";

// La estación de esquí. Un alud parte el pueblo en dos y hay que dar la vuelta por la montaña: un telesilla hasta la ladera, donde se le da la vuelta
// al vigilante por los pinares; otro hasta la cresta, con ventisca, y, para bajar, la cueva de hielo, donde vive una araña.
const char* const kSkiDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# L like ^, but with a lift instead of a ladder. It needs floor under it.
# fog: . clear, ~ foggy: nobody sees far through it.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The ski station
tip: An avalanche has cut the village in two. The only way round is over the mountain: up in the chairlift, across the blizzard and down the ice cave.
seed: h57
gravity: yes
land: snow
clever: yes
guard 1: route 7,3,5 10,3,5 10,3,7 7,3,7
hunter 2: route 8,5,1 12,5,2 10,5,3 4,5,3
spider 3: route 11,3,3 4,3,3 9,3,1

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |  ^|   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |  L|K  |       |       |   |   |   |               |   |
+---+   +-D-+   +   +---+   +---+---+---+---+---+   +   +---+
|                           |   |   |                       |
+---+   +---+-D-+-=-+---+   +   +---+   +   +---+-=-+---+---+
|   |       |       |P  =   |   |   |       B   |      ^|   |
+---+---+   +   +   +   +   +   +---+   +   +   +---+   +   +
|           =   |  ^    D       |   |       |           =   |
+   +   +   +---+-=-+---+   +---+---+   +---+---+-=-+---+---+
|S                          |   |   |                K  |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |*  |   |   |  ^|   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |           |   |   |
+---+---+---+   +---+---+   +---+---+---+   +---+---+---+---+
|   |   |   |V              |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+   +---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |                   |   |   |   |   |
+---+---+---+---+---+---+---+---+-:-+---+-:-+---+---+---+---+
|   |      L|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+-D-+---+---+---+---+---+---+---+-=-+---+---+
|   |   |   |           =   |   |   |   |   =           |   |
+---+---+---+---+   +   +---+---+---+---+---+   +   +---+---+
|   |   |   =!          |   |   |   |   |   |E  |       =   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |b  |   |   |*          |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |  ^|   |   |   |   |
+---+---+---+   +---+---+---+---+   +---+   +---+---+---+---+
|   |   |   |                     3         |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |           |a      |                       A  L|   |   |
+---+   +---+   +-=-+-D-+   +---+---+   +   +---+-=-+---+---+
|*                      |   |   |   |                       |
+   +   +   +---+   +   +   +---+---+   +---+   +---+   +---+
|           |   |   |             1     |   |           |   |
+---+---+   +---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |  ^|   |   |        *  |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+---+---+---+---+---+---+
|   |               |   |   |               |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |               |   |   |   |   |   |   |   |
+---+---+---+---+---+-:-+---+-:-+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |      L|   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |             2         |   |           |   |
+---+   +   +---+   +---+---+   +---+---+---+   +   +   +---+
|*  |   D               |   |               |            T  |
+   +-=-+   +   +---+   +---+   +---+   +   +---+---+---+   +
|                       |                   |   |           |
+---+   +   +   +---+   +   +---+---+   +---+---+   +   +---+
|   |           |   |           |   |                   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSTSS
SSSSSSSSSSSSTSS
SSSSSSSSSSSSTSS
SSSSSSSSSSSSTSS
FFWFFFFFSFFFFFF
FFFFFFFFSFFFFFF
FFFWWWFFSFFWWWF
FFFWWWFFSFFWWWF
FFFFFFFFSFFFFFF

walls 2
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSTSSTSSSSSSSS
SSSTSSTSSSTTTSS
SSSTTTTSSSTSSSS
SSSSSSTSSSTSSSS
SSSSSSTTTTTSSSS
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAWWWAAAAAWWWA
AAAWWWAAAAAWWWA
AAAAAAAAAAAAAAA

walls 3
SSSTSSTTTSSSSSS
SSSTSSSSTSTSSSS
SSSTTTTTTTTSSSS
SSSSSSSSSSSSSSS
FFFFWWFFFFFFWWF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 4
STSSTTTSSSSSSSS
STTTTSSTTTTSSSS
SSSSTSSTSSSSSSS
SSSSTTTTSSSSSSS
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 5
FWFFFFFFFFFFFFF
FWFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 6
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

lights 1
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 3
...x..xxx......
...x....x.x....
...xxxxxxxx....
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 6
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

fog 1
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

fog 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

fog 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

fog 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

fog 5
~.~~~~~~~~~~~~~
~.~~~~~~~~~~~~~
~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~
...............
...............
...............
...............
...............
...............
...............
...............

fog 6
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

sounds
wind 8,3,7 8
wind 8,5,4 16

signs
board 1,1,11 north Ski station. Danger of avalanches: the road is closed

objects
snowman 7,1,12 south 2
snowman 11,1,12 south 3
snowman 10,1,10 west 2
snowman 3,5,4 south 3
tree 3,5,1 east 3
bush 5,5,1 north 1
tree 8,5,1 north 3
tree 9,5,1 north 7
bush 10,5,1 south 1
bush 13,5,1 north 6
tree 1,5,2 east 3
tree 4,5,2 north 3
tree 5,5,2 south 4
tree 8,5,2 west 4
tree 11,5,2 east 4
bush 13,5,2 south 3
tree 14,5,2 south 3
bush 1,5,3 west 3
tree 6,5,3 east 4
tree 11,5,3 south 4
tree 13,5,3 north 4
bush 14,5,3 north 6
tree 15,5,3 south 3
tree 2,5,4 west 4
tree 4,5,4 south 3
bush 6,5,4 west 2
bush 8,5,4 south 1
tree 13,5,4 south 3
tree 14,5,4 east 3
tree 3,3,5 north 4
bush 4,3,5 east 1
shelf 5,3,5 west 1
crate 6,3,5 east 2
bush 9,3,5 north 2
tree 11,3,5 north 3
bush 6,3,6 east 1
tree 7,3,6 west 3
tree 10,3,6 west 7
bush 11,3,6 south 4
tree 15,3,6 east 3
bush 1,3,7 west 2
tree 5,3,7 south 4
bush 6,3,7 west 3
bush 8,3,7 north 6
bush 12,3,7 west 6
crate 3,1,8 north 2
tree 11,1,8 west 3
tree 1,1,9 west 4
tree 3,1,9 south 7
bush 10,1,9 north 2
tree 11,1,9 north 4
tree 14,1,9 south 7
barrel 5,2,9 north 3
tree 3,1,10 east 4
shelf 5,1,10 east 5
tree 8,1,10 east 3
shelf 13,1,10 west 5
crate 4,1,11 south 4
tree 8,1,11 south 3
tree 2,1,12 south 3
tree 5,1,12 south 3
tree 12,1,12 north 4
lamp 2,5,1 up 2
lamp 4,3,2 up 4
lamp 9,3,2 up 5
lamp 5,4,2 up 3
lamp 11,4,2 up 2
sconce 2,5,2 west 1
lamp 11,2,4 up 7
lamp 5,3,5 up 4
lamp 13,1,6 up 5
lamp 9,2,7 up 2
lamp 13,1,10 up 9
sconce 4,2,10 west 4
lamp 5,2,10 up 9
lamp 13,2,10 up 1
lamp 4,1,11 up 4
sconce 5,2,11 south 7
lamp 13,2,11 up 2
puddle 6,5,2 down 5
puddle 1,5,3 down 5
puddle 6,5,3 down 6
puddle 2,5,4 down 2
puddle 11,3,6 down 4
puddle 10,1,10 down 1
puddle 10,1,11 down 3

characters
explorer 4,1,10
robot 11,1,9
critter 7,1,10
)";

// Las ruinas de la selva. La pirámide tiene la entrada sellada: a la cripta, donde está la llave del templo, se llega buceando desde el cenote. Hay
// que rescatar a dos personas, una perdida en la selva y otra en una terraza, y arriba da vueltas un tirador.
const char* const kRuinsDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# Y someone trapped: the exit stays closed until they all follow you.
# current: where the water flows: > < ^ v as on the map, u up and d down; . still.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The jungle ruins
tip: Two explorers are lost, and the temple stays closed without its key. The front of the pyramid is sealed, but the pool goes a long way under it.
seed: h58
gravity: yes
land: jungle
clever: yes
guard 1: route 5,2,10 2,2,14 8,2,14 11,2,9
spider 2: route 6,2,4 10,2,4 10,2,2
shooter 3: route 6,4,2 10,4,2 10,4,6 6,4,6
guard 4: still only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |  ^|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |           |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |           |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |*      |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |                   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +   +   +---+
|   |   |   |   |   |   |   |   |   |   |   |  ^        |   |
+---+---+---+---+---+---+---+---+---+---+---+   +   +   +---+
|   |   |   |   |   |   |   |   |   |   |   |           |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|    Y          |   |   |   |   |   |   |   |            *  |
+   +---+   +   +---+---+---+---+---+---+---+   +   +---+   +
|   |       |   |   |                   |   |   |   |K  |   |
+   +   +---+   +---+   +---+---+---+   +---+   +---+   +   +
|*              |   |   |   |   |   |   |   |       D   |   |
+   +---+---+   +---+   +---+---+---+   +---+   +   +-:-+---+
|       |   |   |   |         2         |   |               |
+---+---+---+   +---+   +---+---+---+   +---+   +---+---+   +
|           |   |   |   |   |   |   |   |   |           |   |
+   +---+---+   +---+   +---+---+---+   +---+   +   +---+   +
|   |           |   |*   K      |   |a  |   |       |   |   |
+   +   +   +   +---+---+---+   +---+---+---+   +   +---+   +
|   |P  |   |   |   |   |   |   |   |   |   |   |       |   |
+---+   +   +---+---+---+---+-?-+---+---+---+---+   +   +   +
|   |   |                      ^                    |       |
+---+   +---+   +   +---+---+   +   +---+   +   +   +---+   +
|       |       |   |                   |    !  |           |
+   +---+   +---+---+   +---+   +---+---+   +   +   +---+   +
|       |         1                 |   |                   |
+---+---+---+---+   +---+   +---+   +---+   +---+---+---+   +
|                       |                   |   |   |   |   |
+   +   +---+   +   +---+   +   +---+---+   +---+---+---+   +
|       |   |       |   |       |               |   |   |   |
+   +   +---+   +---+---+---+   +   +   +   +---+---+---+   +
|                       |               |   |   |   |   |   |
+   +   +   +---+---+   +   +---+---+   +---+---+---+---+   +
|       |           |       |   |   |   |       |           |
+---+   +---+---+   +   +---+   +---+   +   +   +   +   +   +
|S               *      |                   |       |    T  |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |                           |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |  ^|   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |V  |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |               |Y          |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |         3         |   |   |   |   |   |
+---+---+---+---+---+   +---+-=-+---+   +---+---+---+---+---+
|   |   |   |   |   |   |     4     |   |   |   |   |   |   |
+---+---+---+---+---+   +   +---+   +   +---+---+---+---+---+
|   |   |   |   |   |   A       |E  =       |   |   |   |   |
+---+---+---+---+---+   +   +   +   +   +---+---+---+---+---+
|   |   |   |   |   |   |   |       |   |   |   |   |   |   |
+---+---+---+---+---+   +---+-=-+---+   +---+---+---+---+---+
|   |   |   |   |   |                   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC
CCCCCCCCCCCFFFC
CCCCCCCCCCCFFFC
CCCCCCCCCCCFFFC
CCCCCCCCCCCCCCC
CCCCCCCCCCCCCCC

walls 2
FFFFCCCCCCCFFFF
FFFFCCCCCCCFFWF
FFFFCCCCCCCFFWF
FFFFCCCCCCCFFFF
FFFFCCCCCCCFFFF
FFFFCCCCCCCFFFF
FFFFCCCCCCCFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFAAAF
FFFFFFFFFFFFAAF
FFFFFFFFFFFAAAF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF

walls 3
AAAAAAAAAAAAAAA
AAAAACCCCCAAAAA
AAAAACCCCCAAAAA
AAAAACCCCCAAAAA
AAAAACCCCCAAAAA
AAAAACCCCCAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAACCCAAAAAA
AAAAAACCCAAAAAA
AAAAAACCCAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

lights 1
---------------
---------------
---------------
---------------
---------------
---------------
---------------
---------------
---------------
---------------
...............
...............
...............
...............
...............

lights 2
....-------....
....-------....
....-------....
....-------....
....-------....
....-------....
....-------....
...............
...............
...............
...............
...............
...............
...............
...............

lights 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 1
...............
.....~.........
.....~~~.......
.......~.......
.......~.......
.......~~~.....
.........~.....
.........~.....
........~~.....
.........~.....
.........~~~~~.
...........~~~.
...........~~~.
...............
...............

water 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

current 1
...............
...............
...............
...............
...............
...............
.........^.....
.........^.....
.........^.....
.........^.....
.........^.....
...............
...............
...............
...............

current 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

current 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

current 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

current 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

sounds
dripping 9,1,9 8
crickets 4,2,12 8
birds 11,2,11 8

objects
statue 4,2,8 north 2
statue 7,3,7 north 1
statue 5,3,2 east 3
statue 9,3,1 south 2
statue 7,4,2 south 3
statue 8,2,6 north 3
statue 10,2,6 east 1
statue 9,4,6 north 3
tree 4,2,1 east 8
barrel 6,3,1 south 3
tree 1,2,2 east 8
barrel 8,2,2 south 4
banner 9,2,2 south 4
tree 13,2,2 west 1
shelf 14,2,2 north 1
tree 15,2,2 west 1
crate 11,3,2 east 6
crate 8,4,2 north 3
crate 10,4,2 east 1
tree 1,2,3 west 8
barrel 10,2,3 west 6
tree 15,2,3 west 1
barrel 5,3,3 east 3
barrel 6,4,3 west 2
armor 7,4,3 north 4
banner 8,4,3 south 1
bush 4,2,4 east 5
banner 6,2,4 west 2
armor 7,2,4 north 4
banner 10,2,4 east 6
tree 12,2,4 west 1
tree 14,2,4 south 8
crate 11,3,4 west 1
crate 6,4,4 west 6
banner 8,4,4 north 3
tree 1,2,5 north 8
tree 3,2,5 east 1
bush 13,2,5 north 1
bush 14,2,5 east 3
barrel 11,3,5 west 2
crate 6,4,5 east 5
barrel 7,4,5 south 3
tree 1,2,6 east 1
tree 3,2,6 north 8
tree 4,2,6 east 8
barrel 10,2,6 west 5
crate 5,3,6 west 6
barrel 8,2,7 east 4
tree 12,2,7 south 1
crate 6,3,7 south 4
barrel 9,3,7 north 5
barrel 10,3,7 south 4
tree 3,2,8 west 8
tree 7,2,8 north 8
tree 11,2,8 north 8
tree 12,2,8 north 8
tree 14,2,8 west 8
tree 15,2,8 east 8
tree 3,2,9 north 8
bush 5,2,9 south 5
bush 11,2,9 west 1
tree 13,2,9 west 8
tree 15,2,9 east 8
tree 1,2,10 west 8
tree 2,2,10 east 8
bush 5,2,10 north 3
tree 6,2,10 south 8
tree 8,2,10 south 8
tree 9,2,10 east 1
bush 11,2,10 west 1
tree 12,2,10 south 8
bush 13,2,10 south 3
bush 15,2,10 east 5
tree 2,2,11 north 1
tree 6,2,11 east 1
bush 7,2,11 west 3
tree 8,2,11 north 8
tree 9,2,11 south 8
bush 11,2,11 east 4
tree 15,2,11 west 8
tree 2,2,12 east 8
bush 4,2,12 west 6
tree 7,2,12 west 8
tree 9,2,12 north 8
tree 3,2,13 north 8
tree 4,2,13 south 8
tree 8,2,13 south 8
tree 10,2,13 east 8
bush 2,2,14 east 5
bush 6,2,14 west 3
tree 7,2,14 south 8
bush 12,2,14 east 2
tree 14,2,14 north 8
tree 15,2,14 east 8
tree 7,2,15 west 8
bush 8,2,15 south 2
bush 10,2,15 south 2
lamp 6,2,2 up 5
outlet 9,2,2 north 4
sconce 8,1,3 north 4
lamp 9,4,3 up 3
lamp 8,4,4 up 1
sconce 8,1,5 west 6
sconce 10,2,5 west 6
outlet 9,4,5 south 5
lamp 10,2,6 up 6
puddle 9,2,2 down 5
puddle 8,2,4 down 5
puddle 1,2,5 down 2
puddle 15,2,5 down 1
puddle 5,3,5 down 4
puddle 15,2,8 down 6
puddle 3,2,10 down 2
puddle 3,2,11 down 5
puddle 9,2,13 down 2
puddle 15,2,13 down 1
puddle 11,2,14 down 4

characters
critter 9,4,2
explorer 12,2,14
robot 14,2,1
critter 7,3,1
explorer 12,2,2
robot 11,3,4
critter 6,2,11
explorer 4,2,12
)";

// El búnker. La trampilla de la salida se abre con la palanca de la sala de mando, dos plantas más abajo. Se entra por la ventilación, y los
// conductos acortan por donde no caben los vigilantes; los de abajo son de una araña.
const char* const kBunkerDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# levers: the keys that are levers: pulling one opens its door from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The bunker
tip: The hatch to the exit opens from inside, from the control room. Get in through the ventilation: the guards don't fit in the ducts.
seed: h59
gravity: yes
clever: yes
levers: a
guard 1: route 4,2,3 8,2,3 8,2,7 4,2,7
shooter 2: route 1,1,8 8,1,8 8,1,2 8,1,8
spider 3: route 5,1,4 5,1,6 5,1,4 3,1,2
guard 4: random only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|  ^     *            3         |*          |
+   +---+---+---+   +---+---+   +---+   +   +
|   |   |   |   |   |   |   |   D      A    |
+   +---+---+---+   +---+---+   +   +   +   +
|   |   |   |        K  |   |   =     4  a  |
+   +---+---+   +   +   +---+   +---+---+---+
|                               |   |   |   |
+   +---+---+   +   +   +---+   +---+---+---+
|   |   |   |!          |   |   |   |   |   |
+   +---+---+---+   +---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+---+   +---+---+   +---+---+---+
|*                            2 |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|        *  |   |   |   |   |   |   |   |   |
+   +---+   +---+---+---+---+---+---+---+---+
|           D                   =*     ^|   |
+---+   +---+   +---+   +---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+   +---+   +---+   +---+---+---+
|   |   |   | 1 |P       K  |   |   |   |   |
+---+   +---+   +---+   +---+   +---+---+---+
|       |   |   |   |   |   |   |   |   |   |
+   +---+---+   +---+   +---+   +---+---+---+
|T      D                           |   |   |
+---+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |      ^|   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+
|   |       |   |               |   |   |   |
+---+   +   +---+   +---+   +   +---+   +---+
|                   |   |                   |
+   +---+---+   +   +---+   +   +   +---+---+
|       |   |                       =    E  |
+   +---+---+   +---+   +---+   +   +-=-+---+
|   |   |       |   |                       |
+   +---+   +   +---+   +   +   +   +   +   +
|                       |               |   |
+---+   +---+   +   +   +   +---+   +   +---+
|   |                       |   |       |   |
+---+   +   +---+---+   +   +---+---+   +---+
|           |   |                           |
+   +   +   +---+   +   +---+   +---+   +   +
|S                                          |
+---+   +   +---+   +---+   +---+   +   +   +
|   |               |   |   |   |           |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM
MMMMMMMMMMM

walls 2
SSSSSSSSSSS
TTTSSSSSSSS
TTTSSSSSSSS
SMSSSMSSSSS
SMSSSSSSSSS
TTSSSMSSSSS
TTSSSSSSMSS
SSSSSSSSSSS
SSSSSSSSSSS

walls 3
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFSS
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFFF

lights 1
...........
...x.xx....
....x......
...---.....
.xx---x....
...---.....
....x......
...........
...........

lights 2
...........
...........
...........
.x...x.....
.x.........
--...x.....
........x..
........--.
...........

lights 3
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 1
...........
...........
...........
...........
....x......
....x......
...........
...........
...........

water 2
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 3
...........
...........
...........
...........
...........
...........
...........
...........
...........

ceiling 1
...........
...n.nn....
....n......
...........
.nn...n....
...........
....n......
...........
...........

ceiling 2
...........
...........
...........
.n...n.....
.n.........
.....n.....
........n..
...........
...........

ceiling 3
...........
...........
...........
...........
...........
...........
...........
...........
...........

sounds
machine 6,1,5 8
wind 6,3,5 8

signs
note 9,2,8 west They don't fit in the ducts. I do

objects
sconce 3,2,3 south 1
shelf 1,2,3 west 1
crate 9,2,8 west 1
lamp 10,3,3 up 1
lamp 10,1,4 up 1
tree 3,3,1 east 7
bush 7,3,1 north 6
tree 8,3,1 east 1
tree 10,3,1 east 6
barrel 1,1,2 west 5
crate 5,1,2 north 6
crate 8,1,2 east 2
barrel 9,1,2 west 3
vase 2,2,2 south 1
vase 3,2,2 east 2
tree 2,3,2 south 7
bush 4,3,2 north 2
tree 5,3,2 east 4
tree 7,3,2 west 6
tree 9,3,2 north 4
tree 10,3,2 south 5
barrel 8,1,3 west 3
crate 9,1,3 north 4
picture 2,2,3 north 4
vine 4,2,3 north 4
barrel 6,2,3 north 6
tree 2,3,3 south 3
tree 4,3,3 west 3
tree 6,3,3 north 2
bush 7,3,3 south 4
tree 4,3,4 east 4
crate 1,1,5 west 2
crate 8,1,5 east 3
barrel 5,2,5 north 3
vine 7,2,5 east 4
tree 3,3,5 south 7
tree 6,3,5 east 5
bush 7,3,5 west 5
bush 11,3,5 south 6
picture 1,2,6 west 3
vine 8,2,6 east 3
tree 3,3,6 north 3
tree 5,3,6 south 7
bush 7,3,6 east 3
crate 8,1,7 east 1
plant 1,2,7 west 5
vase 4,2,7 south 6
barrel 5,2,7 south 5
barrel 6,2,7 south 2
barrel 8,2,7 south 4
tree 3,3,7 east 7
tree 7,3,7 south 6
bush 9,3,7 north 4
tree 6,3,8 south 1
bush 7,3,8 north 6
tree 8,3,8 south 2
bush 9,3,8 north 5
tree 11,3,8 east 2
tree 2,3,9 west 7
bush 10,3,9 south 2
tree 11,3,9 south 6
outlet 1,1,2 north 4
sconce 3,1,2 south 7
drain 5,1,2 down 1
outlet 9,1,2 south 2
outlet 11,1,3 east 3
drain 1,2,3 down 6
sconce 5,2,3 north 3
sconce 8,2,3 north 1
sconce 10,3,3 north 8
lamp 1,1,4 up 8
drain 6,1,4 down 5
lamp 11,1,4 up 1
lamp 1,1,5 up 3
lamp 4,2,5 up 5
sconce 5,2,5 west 9
lamp 6,2,5 up 2
sconce 1,1,6 west 3
drain 1,2,6 down 6
lamp 1,1,7 up 2
lamp 8,1,7 up 6
sconce 2,1,8 south 3
lamp 3,1,8 up 1
lamp 4,1,8 up 2
outlet 5,1,8 south 2
sconce 6,1,8 south 2
sconce 7,1,8 north 3
lamp 9,2,8 up 4
puddle 1,1,2 down 4
puddle 2,1,2 down 2
puddle 9,1,2 down 1
puddle 10,1,2 down 4
puddle 11,1,3 down 5
puddle 7,2,3 down 4
puddle 9,2,3 down 6
puddle 8,1,4 down 3
puddle 4,2,4 down 1
puddle 4,2,5 down 6
puddle 8,2,5 down 1
puddle 5,1,8 down 4
puddle 7,1,8 down 4
puddle 8,3,8 down 6

characters
explorer 4,2,4
robot 6,3,5
critter 6,3,7
explorer 11,3,8
robot 9,3,4
)";

// La obra. Hasta la planta 3 se sube por escaleras, pero a lo alto solo llega el montacargas, que se abre a un lado distinto en cada una. Una
// palanca abre su foso desde la calle, para no repetir la subida; la llave de la grúa está en la oficina de la 4.
const char* const kSiteDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# levers: the keys that are levers: pulling one opens its door from afar.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# falls: with 'yes', falling three floors or more hurts.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The building site
tip: The only way to the top is the freight lift. Call it, and look before you step in: falling hurts here.
seed: h60
gravity: yes
falls: yes
clever: yes
levers: b
guard 1: route 4,5,3 6,5,5
guard 2: route 4,4,2 8,4,2 8,4,5 4,4,5
hunter 3: route 8,6,5 4,6,5 4,6,2 8,6,2

floor 1
+---+---+---+---+---+---+---+---+---+
|K              |   |               |
+---+---+   +---+---+---+---+---+   +
|   |   |   |      ^|   |   |   |   |
+   +---+   +   +---+---+---+---+   +
|           |   |   |   |   |   |   |
+   +---+---+   +---+---+---+---+---+
|   |   |   |   |   |  h|   |   |   |
+   +---+   +   +---+   +---+---+---+
|           D   |   |   |   |   |   |
+---+   +   +---+---+   +---+---+   +
|       |   |   |   |   |*     ^|   |
+   +   +   +---+---+-B-+---+---+   +
|S                                  |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+-:-+---+---+
|   |   |   :P                  :   |
+---+---+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+   +---+
|   |   |   :    T  :  h|   |   :   |
+---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |  ^|   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |  ^|   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-:-+---+
|   |   |   |   |   |   |   |*  |   |
+---+---+---+---+---+---+---+   +---+
|   |   |   |   |               :   |
+---+---+---+---+   +---+   +---+---+
|   |   |   |   |      h    |   |   |
+---+---+---+---+   +---+   +---+---+
|   |   |   :                   |   |
+---+---+---+   +---+---+   +---+---+
|   |   |   |    b  |   |      ^|   |
+---+---+---+-:-+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+-:-+---+-:-+---+---+
|   |   |   :                   :   |
+---+---+---+   +---+---+-D-+   +---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +   +---+
|   |   |   : 2        h:a  =   :   |
+---+---+---+   +---+---+---+   +---+
|   |   |   |                   |   |
+---+---+---+   +---+---+---+   +---+
|   |   |   :           |   |  ^|   |
+---+---+---+---+-:-+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   :*  |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+
|   |   |   | 1 |   |* h|   |K  |   |
+---+---+---+   +---+   +---+   +---+
|   |   |   :!          |   |   :   |
+---+---+---+---+---+   +---+   +---+
|   |   |   |   |   |           |   |
+---+---+---+---+---+-:-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |                   |   |
+---+---+---+   +---+   +   +   +---+
|   |   |   |   |   |   |*  |   |   |
+---+---+---+   +---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+   +---+
|   |   |   |                 3 |   |
+---+---+---+   +---+---+---+   +---+
|   |   |   |  ^|   |           |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 7
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |               |   |   |
+---+---+---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |
+-=-+-=-+---+   +---+---+   +---+---+
=E      A       |   |   |   |   |   |
+-=-+-=-+---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+---+
|   |   |   |   |   |   |*  |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFF
FFFSSSSSF
FFFSSSSSF
FMFSSSSSF
FFFSSSSSF
FFFSSSSSF
FFFFFFFFF

walls 2
AAAAAAAAA
AAASSSSSA
AAASSSSSA
AMASSSSSA
AAASSSSSA
AAASSSSSA
AAAAAAAAA

walls 3
AAAAAAAAA
AAASSSSSA
AAASSSSSA
AMASSSSSA
AAASSSSSA
AAASSSSSA
AAAAAAAAA

walls 4
AAAAAAAAA
AAABBBBBA
AAABBBBBA
AMABBBBBA
AAABBBBBA
AAABBBBBA
AAAAAAAAA

walls 5
AAAAAAAAA
AAAWWWWWA
AAAWWWWWA
AMAWWWWWA
AAAWWWWWA
AAAWWWWWA
AAAAAAAAA

walls 6
AAAAAAAAA
AAAAAAAAA
AAAAASSAA
AMAAASAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA

walls 7
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
MMAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA

sounds
machine 4,1,4 4
wind 4,6,4 8

signs
board 6,6,2 north Hard hats only beyond this point

objects
tree 4,1,1 east 7
bush 6,1,1 west 4
tree 7,1,1 south 5
tree 9,1,1 east 5
tree 1,1,2 north 5
crate 4,6,2 north 5
barrel 5,6,2 south 6
crate 6,6,2 north 1
barrel 8,6,2 east 2
tree 1,1,3 west 3
crate 4,1,3 west 3
crate 6,6,3 west 2
barrel 8,6,3 east 2
barrel 7,7,3 west 4
tree 3,1,4 north 5
barrel 7,4,4 south 6
crate 4,5,4 east 6
tree 2,1,5 north 5
barrel 5,4,5 north 2
crate 6,5,5 east 2
crate 4,6,5 west 1
crate 7,7,5 east 5
bush 1,1,6 north 3
tree 2,1,6 east 5
bush 3,1,6 west 5
crate 7,1,6 north 6
crate 8,1,6 north 6
barrel 6,4,6 east 1
crate 6,6,6 west 4
crate 7,6,6 north 3
crate 7,7,6 west 3
bush 2,1,7 south 1
tree 6,1,7 south 7
tree 9,1,7 south 6
lamp 4,1,2 up 2
sconce 6,2,2 south 2
sconce 7,2,2 south 3
sconce 8,3,2 east 3
lamp 8,2,3 up 1
lamp 4,4,3 up 9
lamp 7,3,4 up 3
lamp 4,5,4 up 2
sconce 8,2,5 south 1
sconce 5,3,5 south 3
sconce 6,3,5 north 3
lamp 8,3,5 up 1
sconce 4,4,5 west 2
lamp 7,4,5 up 4
sconce 8,4,5 east 4
lamp 5,5,5 up 2
lamp 8,5,5 up 2
sconce 6,1,6 east 2
lamp 7,1,6 up 1
lamp 4,3,6 up 8
sconce 6,4,6 north 3
puddle 3,1,3 down 2
puddle 4,1,3 down 3
puddle 7,4,3 down 4
puddle 1,1,4 down 2
puddle 6,4,5 down 2
puddle 3,1,6 down 1

characters
robot 9,1,3
critter 4,6,3
explorer 1,1,3
robot 5,1,2
)";

// La plataforma. A la cubierta solo se sube buceando, por la piscina de en medio. La llave de las cabinas está en lo alto de la torre: se sube en el
// montacargas y se baja igual, porque caer a la cubierta duele.
const char* const kRigDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# falls: with 'yes', falling three floors or more hurts.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The oil rig
tip: The rig has no stairs to the sea: dive, and come up through the pool in the middle. The key to the cabins is on top of the derrick.
seed: h61
gravity: yes
falls: yes
land: coast
clever: yes
guard 1: route 5,3,4 7,3,4 7,3,6 5,3,6
shooter 2: route 9,4,4 3,4,4 3,4,7 9,4,5

floor 1
+---+---+---+---+---+---+---+---+---+---+---+
|*                          |               |
+   +   +   +   +   +   +   +   +   +   +   +
|                   |                    *  |
+   +---+   +---+   +   +   +---+   +   +   +
|           |   |           |   |           |
+   +   +   +---+   +   +   +---+---+   +   +
|           |                               |
+   +   +   +   +   +   +   +   +   +   +   +
|                      ^                |   |
+   +---+   +   +   +   +   +   +   +   +   +
|                                           |
+---+---+---+---+   +   +   +---+   +   +   +
|   |   |   |   |       |   |   |           |
+---+---+---+---+   +   +   +---+   +---+   +
|   |   |   |      ^                |       |
+---+---+---+   +   +   +   +   +   +   +   +
|   |   |   |                               |
+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |  ^|   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|        T  |   |   |   |   |   |   |   |   |
+   +   +   +---+---+---+---+---+---+---+---+
|                   |   |   |   |   |   |   |
+   +   +   +---+---+---+---+---+---+---+---+
|S          |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |  h|   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+
|   |   |   |               |P  =   |   |   |
+---+---+---+   +   +   +   +   +---+---+---+
|   |   |   =   | 1 |   |   D   =   |   |   |
+---+---+---+   +   +   +   +   +---+---+---+
|   |   |   =   |           |*  |   |   |   |
+---+---+---+   +   +---+---+---+---+---+---+
|   |   |   |  ^|K  |   |   |   |   |   |   |
+---+---+---+---+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-=-+---+---+---+
|   |   |*      |   |   |   |      ^|   |   |
+---+---+   +---+---+---+---+   +   +---+---+
|   |   |   |   |   |  h|   |       =   |   |
+---+---+   +---+   +   +   +-A-+-=-+---+---+
|   |   |                           |   |   |
+---+---+   +---+   +   +   +   +   +---+---+
|   |   |   |   |                 2 |   |   |
+---+---+   +---+   +   +   +---+   +---+---+
|   |   |                   |   |   |   |   |
+---+---+   +   +   +---+   +---+   +---+---+
|   |   |           |   |        *  |   |   |
+---+---+   +   +   +---+   +   +---+---+---+
|   |   |V       !              |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-=-+---+---+---+
|   |   |   |   |   |   |   =       |   |   |
+---+---+---+---+---+---+---+   +   +---+---+
|   |   |   |   |   |  h|   |    K  =   |   |
+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |           |   |   |
+---+---+---+---+---+---+   +   +   +---+---+
|   |   |   |   |   |   |           |   |   |
+---+---+---+---+---+---+   +   +   +---+---+
|   |   |   |   |   |   |           |   |   |
+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |E  |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |       |a  |   |   |   |   |
+---+---+---+---+   +---+   +---+---+---+---+
|   |   |   |   |           |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFF
FFFFFFFFFFF
FFFMFFFMFFF
FFFFFFFFFFF
FFFFFFFFFFF
FFFFFFFFFFF
SSSMFFFMFFF
SSSFFFFFFFF
SSSFFFFFFFF

walls 2
AAAAAAAAAAA
AAAAAAAAAAA
AAAMAAAMAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
FFFMAAAMAAA
FFFAAAAAAAA
FFFAAAAAAAA

walls 3
AAAAAAAAAAA
AAAAAAAAAAA
AAAMMMMMAAA
AAAMMMMMAAA
AAAMMMMMAAA
AAAMMMMMAAA
AAAMMMMMAAA
AAAAAAAAAAA
AAAAAAAAAAA

walls 4
AAAAAAAAAAA
AAAAMAMWWAA
AAAMAMAWWAA
AAAAAAAAAAA
AAAMAAAAAAA
AAAAAAAMAAA
AAAAAMAAAAA
AAAAAAAAMAA
AAAAAAAAAAA

walls 5
AAAAAAAAAAA
AAAAAAAWWAA
AAAAAMAWWAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA

walls 6
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA
AAAAAAAAAAA

water 1
~~~~~~~~~~~
~~~~~~~~~~~
~~~.~~~.~~~
~~~~~~~~~~~
~~~~~~~~~~~
~~~~~~~~~~~
....~~~.~~~
...~~~~~~~~
...~~~~~~~~

water 2
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 3
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 4
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 5
...........
...........
...........
...........
...........
...........
...........
...........
...........

water 6
...........
...........
...........
...........
...........
...........
...........
...........
...........

sounds
waves 6,1,5 16
machine 6,3,5 8
wind 7,5,5 8

signs
plaque 9,5,3 south Cabins. Quiet: the night shift is asleep

triggers
take 7,6,3 sound 7,6,4 thunder

objects
lamp 9,5,3 up 1
crate 4,4,2 east 4
crate 9,4,2 north 4
crate 5,4,3 east 6
crate 7,4,3 east 2
crate 8,4,3 west 5
picture 8,5,3 west 5
crate 7,6,3 north 1
crate 5,3,4 north 3
crate 8,3,4 north 6
crate 9,4,4 east 2
crate 6,6,4 south 4
crate 4,3,5 east 2
barrel 5,3,5 east 5
barrel 5,4,5 west 4
crate 4,3,6 east 4
barrel 5,3,6 west 3
crate 6,3,6 south 3
crate 7,3,6 south 1
barrel 8,3,6 south 5
crate 7,4,6 east 1
barrel 7,5,6 west 1
crate 9,5,6 east 5
crate 3,4,7 west 4
crate 5,4,7 east 5
crate 7,4,7 west 6
barrel 9,5,7 south 4
crate 5,4,8 south 1
crate 7,4,8 south 6
tree 2,2,9 south 8
tree 3,2,9 south 8
sconce 9,5,3 south 8
lamp 5,3,4 up 2
sconce 7,3,4 east 2
lamp 5,3,5 up 2
sconce 7,3,5 west 9
sconce 4,3,7 south 3
outlet 5,3,7 east 5
puddle 7,4,5 down 2
puddle 3,4,6 down 5
puddle 8,5,7 down 1

characters
robot 8,3,5
critter 7,4,7
explorer 6,4,6
robot 1,2,7
critter 4,2,8
)";

// El metro. Bajo el primer tren se pasa agachado, y el segundo se cruza por dentro. La reja que hay entre los dos vestíbulos se abre desde el de la
// salida, para volver a por lo que falte sin cruzar otra vez las vías.
const char* const kSubwayDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# levers: the keys that are levers: pulling one opens its door from afar.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# i an innocent person, in hiding: a guard who finds them kills them.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The subway
tip: A train is stopped at each platform: crawl under the first and walk through the second. The gate at the way out needs the key from the office.
seed: h62
gravity: yes
clever: yes
levers: b
guard 1: route 3,1,5 11,1,5
guard 2: route 11,1,8 4,1,8 4,1,9 12,1,9
spider 3: route 13,1,4 13,1,2

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|                                                   |
+   +---+   +---+---+   +---+   +---+---+   +---+   +
|*  |   |  ^|   |   |           |   |   |   |   |*  |
+   +---+---+---+---+   +---+   +---+---+   +---+   +
|   |   |   |   |*                  |   |    a  | 3 |
+   +---+---+---+---+   +---+   +---+---+-D-+-=-+   +
|             1             |                 i     |
+---+---+---+-=-+-D-+-=-+---+-=-+-D-+-=-+---+---+---+
|   |   |   |                           |   |   |   |
+---+---+---+   +---+---+   +---+---+   +---+---+---+
|   |   |   |    *  |   |   |   |K      |   |   |   |
+---+---+---+---+-=-+---+-D-+---+-=-+-D-+---+---+---+
|   |!                    i     |      ^  2  K  |   |
+---+---+---+   +---+---+---+   +---+---+---+   +---+
|   |   |   |                                   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |           |   |   |   |   |        b  |   |
+---+---+---+---+   +---+---+---+---+   +---+---+---+
|   |  ^|   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+   +---+---+---+
|   |   |   |   |        P  B           |   |   |   |
+---+   +---+---+   +---+---+---+---+   +---+---+---+
|   |               |   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |       A  ^|   |
+---+   +---+---+---+---+---+---+---+   +---+---+---+
|   |T       *  |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |               |   |                       |   |
+---+   +   +---+   +---+   +   +   +   +   +   +---+
|       |   |   |               |                   |
+   +   +   +---+   +   +   +   +---+   +---+   +   +
|                               |   |               |
+   +---+   +   +   +---+   +   +---+   +   +---+   +
|   |   =           |   |                   |   |   |
+   +   +   +   +   +---+---+   +   +   +   +---+   +
|   |                   |   |                       |
+   +---+   +   +   +   +---+---+   +---+   +   +   +
|                                   |   |           |
+   +   +---+   +---+   +   +   +   +---+   +---+---+
|               |   |                       =   |   |
+   +   +   +   +---+---+   +---+   +   +   +   +---+
|                           |   |           |    E  |
+---+   +---+   +   +   +   +---+   +---+   +-=-+-=-+
|   |   |   |            S          |   |           |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSS
SSSSSSSSSSSSS
SSSSSMMMSSSSS
SSSSMMMMMSWWS
SSSSSSSSSSSSS
SSSMMMMMMMSSS
SSSMMMMMMMSSS
SSSSSSSSSSSSS
SSSSSSSSSSSSS

walls 2
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT
TTTTTTTTTTTTT

walls 3
FFFFFFFFFFFFF
FFFFFFFFFFFFF
FFFFFFFFFFFFF
FBFFFFFFFFFFF
FBFFFFFFFFFFF
FFFFFFFFFFFFF
FFFFFFFFFFFBB
FFFFFFFFFFFBB
FFFFFFFFFFFFF

vaults 1
.............
vvvvvvvvvvvvv
v.........v.v
v.........vvv
vvvvvvvvvvvvv
...vvvvvvv...
...vv.v.vv...
.vvvvvvvv.vv.
...vvvvvvvvv.

lights 1
.............
x...........x
x....xxx....x
x...xxxxx...x
x...........x
.............
.............
.............
.............

lights 2
.............
.............
.............
.............
.............
.............
.............
.............
.............

lights 3
.............
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 1
.............
.............
.....nnn.....
....nnnnn....
.............
.............
.............
.............
.............

ceiling 2
.............
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 3
.............
.............
.............
.............
.............
.............
.............
.............
.............

sounds
dripping 7,1,5 8

signs
plaque 7,3,6 north Line 3. No trains today

objects
lamp 13,3,8 up 1
bush 8,3,1 north 6
bush 10,3,1 north 4
tree 11,3,1 north 4
vine 4,1,2 north 4
vine 5,1,2 north 3
vine 8,1,2 north 2
vine 9,1,2 north 3
tree 2,3,2 east 4
tree 3,3,2 west 7
tree 6,3,2 north 1
tree 8,3,2 east 4
bush 9,3,2 west 2
plant 4,2,3 north 3
plant 12,2,3 south 1
tree 1,3,3 west 1
tree 2,3,3 south 3
tree 10,3,3 west 7
bush 12,3,3 south 6
tree 9,3,4 north 7
bush 11,3,4 east 4
vine 2,1,5 south 4
vine 3,1,5 north 3
barrel 7,1,5 south 2
barrel 8,1,5 west 3
barrel 10,1,5 north 4
picture 5,2,5 west 1
picture 6,2,5 north 5
picture 9,2,5 north 6
tree 1,3,5 east 3
bush 10,3,5 south 5
tree 12,3,5 north 2
barrel 6,1,6 south 2
plant 2,2,6 west 4
picture 4,2,6 south 3
tree 2,3,6 north 7
tree 8,3,6 north 4
tree 9,3,6 east 7
crate 4,1,7 west 6
crate 5,1,7 east 1
picture 10,2,7 west 7
vase 11,2,7 north 4
bush 3,3,7 north 1
tree 4,3,7 east 3
tree 6,3,7 west 3
tree 8,3,7 south 3
tree 10,3,7 north 6
vase 2,1,8 west 5
vine 5,1,8 south 4
vase 6,1,8 north 5
barrel 7,1,8 south 5
vine 8,1,8 east 1
vase 11,1,8 north 5
tree 1,3,8 west 2
tree 6,3,8 north 4
tree 9,3,8 west 2
bush 10,3,8 south 6
tree 11,3,8 east 1
vine 5,1,9 north 3
vine 10,1,9 south 4
tree 2,3,9 south 3
tree 4,3,9 west 5
tree 6,3,9 south 1
tree 9,3,9 south 1
bush 13,3,9 east 4
sconce 3,1,2 north 6
sconce 7,1,2 north 9
lamp 9,1,2 up 4
outlet 12,1,2 south 4
lamp 13,1,2 up 4
lamp 11,1,3 up 2
sconce 13,1,3 east 4
outlet 4,2,3 south 6
sconce 5,2,3 east 9
drain 11,2,3 down 4
outlet 13,1,4 east 6
lamp 5,2,4 up 4
lamp 2,3,4 up 8
drain 3,1,5 down 2
sconce 4,1,5 north 7
lamp 6,1,5 up 3
sconce 9,1,5 north 2
sconce 11,1,5 south 2
lamp 13,1,5 up 5
lamp 5,2,5 up 1
lamp 9,2,5 up 3
drain 6,1,6 down 6
sconce 8,1,6 south 1
lamp 9,1,6 up 2
sconce 10,1,6 east 6
drain 4,2,6 down 2
sconce 4,1,7 south 5
sconce 7,1,7 west 3
outlet 2,2,7 west 5
lamp 7,1,8 up 2
outlet 8,1,8 north 1
lamp 4,2,8 up 5
sconce 10,2,8 south 7
lamp 8,1,9 up 3
lamp 11,1,9 up 1
puddle 12,1,2 down 6
puddle 13,1,3 down 6
puddle 4,2,3 down 6
puddle 5,2,3 down 5
puddle 10,2,3 down 6
puddle 5,3,3 down 1
puddle 13,1,4 down 2
puddle 2,1,5 down 3
puddle 6,1,5 down 4
puddle 8,3,6 down 6
puddle 2,2,7 down 1
puddle 4,1,8 down 1
puddle 3,2,8 down 4
puddle 11,1,9 down 1
puddle 11,3,9 down 6

characters
critter 12,1,9
explorer 1,3,8
robot 5,1,5
critter 13,3,9
explorer 12,3,1
robot 2,2,4
)";

// El parque de atracciones, de noche. En la casa de los espejos vive un espectro y está la llave del túnel; en lo alto de la noria, la palanca que abre
// su final. El túnel está partido en dos: de un trozo al otro se pasa por el teletransporte.
const char* const kFairDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# wraith 1: like guard 1, but it can only be seen in the mirrors and the puddles.
# levers: the keys that are levers: pulling one opens its door from afar.
# x y z teleporters, in pairs: you go into one and come out of the other.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The amusement park
tip: At night the rides run by themselves. In the house of mirrors, trust only the mirrors; and from the top of the big wheel you see it all.
seed: h63
gravity: yes
clever: yes
levers: b
wraith 1: route 1,1,2 4,1,2 4,1,4 2,1,4
guard 2: route 9,1,8 5,1,6 4,1,9 7,1,10
spider 3: route 9,1,5 11,1,3 11,1,5

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|           |   |        *  |   |               |
+---+---+-=-+---+   +---+   +---+   +---+---+   +
|         1     |               =           |   |
+   +   +---+   +   +---+---+   +---+---+   +   +
|   |V   a  |*  |   |  h|       |*  |   |   |x  |
+   +---+---+   +   +   +   +---+   +---+   +---+
|               |           |   |           |   |
+   +   +---+---+   +   +   +---+   +---+   +---+
|   |           D           |   |   |   | 3 |x  |
+-D-+---+---+---+   +   +   +   +   +---+   +   +
|                               A   |       |!  |
+   +   +   +   +---+---+---+   +---+   +---+   +
|           |       |   |   |   |   |    K  |   |
+---+   +---+   +   +---+---+---+---+---+---+-B-+
|   |   |   |    P                2         =   |
+---+   +---+   +---+   +   +---+   +---+---+   +
|               |   |   |   |   |   |   |   =E  |
+   +---+---+   +---+   +   +---+   +---+   +-=-+
|*  |   |            S                   K      |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |  h|   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |      h|   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |            *  |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |  h|   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |    b  |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFSSSS
WWWWFFFFSSSS
WWWWFMFFSSSS
WWWWFFFFSSSS
WWWWFFFFSSSS
FFFFFFFFSSSS
FFFFFWWFSSSS
FFWFFFFFFFFW
FFFFFFFFFWFW
FWFFFFFFFFFF

walls 2
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 3
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 4
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 5
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

lights 1
xx..x...xxxx
........xxxx
........xxxx
........xxxx
........xxxx
........xxxx
........xxxx
.......x....
x...........
........x..x

lights 2
............
............
............
............
............
............
............
............
............
............

lights 3
............
............
............
............
............
............
............
............
............
............

lights 4
............
............
............
............
............
............
............
............
............
............

lights 5
............
............
............
............
............
............
............
............
............
............

sounds
crickets 7,1,5 8

objects
mirror 4,1,3 east 1
mirror 3,1,4 north 1
mirror 4,1,4 east 1
mirror 2,1,2 north 1
mirror 4,1,2 north 1
puddle 9,1,5 down 1
statue 7,1,6 south 1
bush 6,1,1 north 5
tree 6,1,2 south 6
bush 7,1,2 south 5
shelf 3,1,3 east 3
tree 8,1,3 south 5
vase 9,1,3 east 2
vase 11,1,3 west 3
barrel 12,1,3 west 3
barrel 5,3,3 north 6
picture 3,1,4 south 6
tree 5,1,4 west 3
bush 7,1,4 east 2
vine 9,1,4 west 4
crate 5,3,4 west 5
picture 4,1,5 north 8
tree 8,1,5 north 1
barrel 9,1,5 east 5
barrel 12,1,5 east 2
bush 2,1,6 north 2
tree 3,1,6 north 7
tree 5,1,6 south 7
barrel 9,1,6 south 1
vine 12,1,6 east 3
crate 5,3,6 west 6
bush 3,1,7 south 3
tree 4,1,7 west 3
bush 8,1,7 south 1
vase 10,1,7 west 5
vine 11,1,7 east 5
barrel 12,1,7 west 6
crate 7,3,7 south 2
tree 6,1,8 north 2
tree 9,1,8 north 7
crate 6,3,8 south 3
tree 1,1,9 north 7
tree 4,1,9 east 7
tree 6,1,9 west 4
bush 1,1,10 south 1
bush 7,1,10 south 6
tree 8,1,10 south 5
bush 10,1,10 south 2
bush 11,1,10 south 5
sconce 9,1,1 north 6
lamp 10,1,1 up 4
sconce 9,1,2 south 6
sconce 11,1,2 east 6
lamp 4,1,4 up 7
outlet 10,1,4 south 2
sconce 11,1,4 east 5
lamp 1,1,5 up 4
lamp 2,1,5 up 2
lamp 10,1,7 up 5
outlet 11,1,7 south 6
lamp 12,1,7 up 5
puddle 8,1,2 down 6
puddle 11,1,3 down 2
puddle 10,1,4 down 4
puddle 11,1,7 down 6
puddle 9,1,8 down 5
puddle 11,1,10 down 1

characters
robot 5,1,4
critter 10,1,7
explorer 2,1,8
robot 2,1,7
)";

// La central eléctrica. Una palanca en el sótano abre la sala de control, y la de allí, el patio de los transformadores, por donde se sale. Los cables
// cuelgan sobre el agua: se pasa justo después de la descarga.
const char* const kPowerDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# levers: the keys that are levers: pulling one opens its door from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# k a broken cable on the ceiling: every few seconds it gives a shock, and over a pond, to all the water.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The power station
tip: The turbine hall is flooded and has broken cables: cross right after the shock. Each lever opens the way to the next.
seed: h64
gravity: yes
clever: yes
levers: a b
guard 1: route 12,2,7 12,2,3 5,2,3 5,2,7
guard 2: route 11,1,2 5,1,2 5,1,1 11,1,1

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |       |                                   |
+---+   +   +   +   +---+---+---+---+---+   +   +
|           |    *       k                2 =E  |
+   +---+   +-B-+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |*          |   |
+   +---+   +   +---+---+---+---+---+   +   +---+
|           |   |       |   |           |   |   |
+---+   +---+   +   +---+---+   +   +   +   +---+
|   |       D        k           k             ^|
+---+   +   +   +   +   +   +---+   +   +   +---+
|           =K  |    *      |   |K  |       |   |
+   +---+---+---+---+---+---+---+---+---+   +---+
|       |   |   |   |   |   |a              |   |
+   +   +---+---+---+---+---+---+-=-+---+-=-+---+
|S                      |   |   |               |
+   +---+   +   +---+   +   +---+   +   +---+   +
|   |   |T      |   |               |   |   |*  |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+-=-+---+---+---+-=-+---+---+
|   |   |   |   |                               |
+---+---+---+---+   +---+-=-+---+---+---+---+   +
|   |   |   =*  |   |P      |   |   |   |   |   |
+---+---+---+   +   +   +   +---+   +---+---+   +
|   |   |   |       A               |   |   |   |
+---+---+---+---+   +   +   +   +   +---+---+   +
|   |   |   |   |   |V       b      |   |   |   |
+---+---+---+---+   +---+-=-+---+---+---+---+   +
|   |   |   |   |                    !        1 |
+---+---+---+---+-=-+---+---+---+---+---+-=-+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFS
FFFFFFFFFFFS
FFFMMMMMMMMM
FFFMMMMMMMMM
FFFMMMMMMMMM
FFFMMMMMMMMM
FFFMMMMMMMMM
FFFFFFFFFFFF
FFFFFFFFFFFF

walls 2
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAMMMMMMMMM
AAAMMMMMMMMM
AAAMMMMMMMMM
AAAMMMMMMMMM
AAAMMMMMMMMM
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 3
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

water 1
............
............
............
............
.....----...
............
............
............
............

water 2
............
............
............
............
............
............
............
............
............

water 3
............
............
............
............
............
............
............
............
............

ceiling 1
............
............
............
............
............
............
............
............
............

ceiling 2
............
............
.......v....
............
............
............
........v...
............
............

ceiling 3
............
............
............
............
............
............
............
............
............

sounds
machine 7,1,5 16

signs
plaque 1,1,6 north High voltage. Do not touch the cables

triggers
take 8,1,7 sound 5,2,5 machine
take 8,2,6 sound 4,1,2 machine

objects
bush 3,1,1 east 1
bush 4,1,1 north 2
tree 6,1,1 south 5
bush 8,1,1 north 1
bush 1,1,2 north 6
tree 5,1,2 south 1
bush 10,1,2 south 2
barrel 4,1,3 east 4
barrel 9,1,3 west 1
crate 10,1,3 north 5
crate 11,1,3 east 5
barrel 6,2,3 south 4
barrel 12,2,3 east 1
tree 1,1,4 west 5
bush 2,1,4 north 4
crate 4,1,4 west 3
crate 6,1,4 south 5
crate 4,2,4 north 1
crate 9,2,4 north 4
barrel 12,2,4 east 6
crate 4,2,5 west 4
barrel 8,2,5 north 3
tree 2,1,6 south 1
crate 4,1,6 south 2
crate 9,1,6 west 4
crate 11,1,6 east 2
crate 9,2,6 south 3
crate 8,1,7 west 1
crate 10,1,7 south 1
crate 6,2,7 south 6
crate 10,2,7 north 3
barrel 12,2,7 south 3
tree 4,1,8 north 7
tree 7,1,8 north 5
tree 10,1,8 north 7
bush 1,1,9 south 1
tree 4,1,9 south 1
tree 10,1,9 west 6
bush 12,1,9 south 3
lamp 12,1,1 up 8
sconce 4,1,3 west 7
lamp 10,1,3 up 1
lamp 11,1,3 up 7
lamp 5,2,3 up 1
sconce 9,2,3 north 8
lamp 11,2,3 up 1
sconce 4,1,4 east 2
sconce 8,1,4 north 6
lamp 10,1,4 up 3
sconce 9,2,4 west 1
outlet 12,2,4 west 5
lamp 6,2,5 up 1
drain 9,1,6 down 1
lamp 11,1,6 up 1
lamp 5,2,6 up 7
lamp 6,2,6 up 1
drain 7,2,6 down 2
sconce 9,2,6 east 3
sconce 12,2,6 west 3
lamp 8,1,7 up 1
lamp 10,1,7 up 3
lamp 8,2,7 up 5
sconce 11,2,7 north 3
puddle 4,1,1 down 4
puddle 5,1,1 down 1
puddle 12,1,1 down 6
puddle 12,2,4 down 5
puddle 5,2,5 down 3
puddle 8,1,7 down 1
puddle 6,1,8 down 4
puddle 12,1,8 down 4

characters
explorer 9,1,9
robot 4,1,2
critter 4,1,9
explorer 7,1,9
)";

// La torre en llamas. No hay vigilantes, solo fuego y humo: hay que sacar a tres personas y subirlas a la azotea. A la última planta solo se llega en
// el montacargas, y por su hueco también se cae.
const char* const kFireDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# ground: . cool, ~ red hot: standing on it burns.
# fog: . clear, ~ foggy: nobody sees far through it.
# falls: with 'yes', falling three floors or more hurts.
# K a medikit, H an extra heart, V an armor that takes one hit.
# U a suit against the burning floor and Q four times the strength, for a while.
# Y someone trapped: the exit stays closed until they all follow you.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The burning tower
tip: Three people are trapped by the fire, and the helicopter won't leave without them. Never stop on the embers.
seed: h65
gravity: yes
falls: yes

floor 1
+---+---+---+---+---+---+---+---+---+
|   |               |   |           |
+---+   +---+---+---+---+---+   +---+
|       |   |   |   |   |   |   |   |
+   +   +---+---+---+---+---+   +---+
|   |   |  ^|   |   |   |   |       |
+   +   +   +---+---+---+---+   +   +
|       |   |   |   |   |*  |       |
+---+   +   +---+---+---+   +   +   +
|   |   |   |   |   |   |   |       |
+---+   +   +---+---+---+   +   +   +
|       |                   |       |
+   +   +---+---+-D-+---+---+   +   +
|                                   |
+   +---+   +---+   +   +   +---+---+
|    S      |   |               |   |
+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   =                   |   |   |
+---+---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   =   |   |
+---+---+---+---+   +---+   +---+---+
|   |   |   |   |  h|   |   |   |   |
+---+---+---+---+---+---+   +---+---+
|   |   |K  |   |   |   |   =   |   |
+---+---+   +---+---+---+   +---+---+
|   |   =                  ^|   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   =                   |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |   |   |   =   |   |
+---+---+   +---+---+---+   +---+---+
|   |   =   D*  |  h|U      |   |   |
+---+---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   =   |   |
+---+---+   +---+   +---+   +---+---+
|   |   =            H  |   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   =  ^             K  |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |   |   |   =   |   |
+---+---+   +---+---+---+   +---+---+
|   |   =   DY  |  h        |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |*  |   |   =   |   |
+---+---+   +---+   +---+   +---+---+
|   |   =                   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+---+---+---+---+
|   |   =           |   |   |   |   |
+---+---+   +---+   +---+---+---+---+
|   |   |   |   |   |   |K  =   |   |
+---+---+   +---+   +---+   +---+---+
|   |   =   |   |  h|Y      |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |*  |   |   =   |   |
+---+---+   +---+   +---+   +---+---+
|   |   =                   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   =                a  |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |   |   |   =   |   |
+---+---+   +---+---+---+   +---+---+
|   |   =           |  ^A   |   |   |
+---+---+   +---+---+---+   +---+---+
|   |   |   |   |Y  |   |   =   |   |
+---+---+   +---+   +---+   +---+---+
|   |   =                   |   |   |
+---+---+---+-=-+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

floor 7
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |           |   |   |   |
+---+---+---+   +---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+   +---+---+---+
|   |   |   |               |   |   |
+---+---+---+   +   +   +   +---+---+
|   |   |   |E           *  |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFF
FFSSSSSFF
FFSSSSSFF
FFSSSSSFF
FFSSSSSFF
FFSSSSSFF
FFFFFFFFF
FFFFFFFFF

walls 2
AAAAAAAAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AAAAAAAAA
AAAAAAAAA

walls 3
AAAAAAAAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AAAAAAAAA
AAAAAAAAA

walls 4
AAAAAAAAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AAAAAAAAA
AAAAAAAAA

walls 5
AAAAAAAAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AABBBBBAA
AAAAAAAAA
AAAAAAAAA

walls 6
AAAAAAAAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AATTTTTAA
AAAAAAAAA
AAAAAAAAA

walls 7
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA
AAAAAAAAA

ground 1
.........
.........
.........
.........
.........
.........
.........
.........

ground 2
.........
....~....
.........
......~..
.........
.........
.........
.........

ground 3
.........
....~....
..~...~..
.........
.........
...~.....
.........
.........

ground 4
.........
....~....
......~..
.........
......~..
...~.....
.........
.........

ground 5
.........
...~.....
.........
..~......
......~..
....~....
.........
.........

ground 6
.........
...~~....
.........
.........
..~...~..
.....~...
.........
.........

ground 7
.........
.........
.........
.........
.........
.........
.........
.........

fog 1
.........
.........
.........
.........
.........
.........
.........
.........

fog 2
.........
.........
.........
.........
.........
.........
.........
.........

fog 3
.........
.........
.........
.........
.........
.........
.........
.........

fog 4
.........
.........
.........
.........
.........
.........
.........
.........

fog 5
.........
..~~~....
..~.~.~..
..~.~~~..
..~.~.~..
..~~~~~..
.........
.........

fog 6
.........
.........
.........
.........
.........
.........
.........
.........

fog 7
.........
.........
.........
.........
.........
.........
.........
.........

sounds
wind 5,7,5 8

objects
bush 4,1,1 north 3
bush 7,1,1 west 3
tree 8,1,1 north 2
bush 9,1,1 east 3
tree 2,1,2 east 3
plant 3,2,2 north 5
mirror 5,4,2 north 5
vase 7,4,2 east 5
plant 3,6,2 north 1
tree 8,1,3 west 3
crate 4,7,3 north 5
barrel 6,7,3 east 2
vine 7,1,4 north 1
tree 8,1,4 west 1
barrel 4,3,4 south 3
picture 7,3,4 east 7
plant 4,4,4 east 1
vase 6,4,4 north 4
crate 6,5,4 north 2
barrel 7,5,4 east 4
picture 6,6,4 west 3
picture 7,6,4 east 8
barrel 7,1,5 east 1
tree 8,1,5 west 5
vase 3,2,5 north 5
plant 7,2,5 west 1
plant 5,4,5 east 1
plant 5,6,5 north 1
crate 4,7,5 west 4
barrel 7,7,5 east 3
vine 4,1,6 north 1
tree 9,1,6 east 3
plant 5,4,6 south 2
barrel 7,5,6 south 1
barrel 6,7,6 south 1
bush 2,1,7 south 6
tree 3,1,7 north 3
bush 6,1,7 north 1
tree 8,1,7 south 4
tree 6,1,8 south 4
tree 7,1,8 south 4
tree 8,1,8 south 5
lamp 5,2,2 up 1
drain 3,3,2 down 6
drain 6,3,2 down 4
sconce 4,4,2 south 5
sconce 5,4,2 south 3
sconce 6,4,2 south 9
sconce 7,4,2 north 3
lamp 3,6,2 up 1
drain 7,6,2 down 4
drain 3,1,3 down 4
lamp 7,3,3 up 2
lamp 3,4,3 up 6
lamp 7,5,3 up 1
lamp 3,6,3 up 1
lamp 7,6,3 up 3
drain 4,4,4 down 6
lamp 6,4,4 up 3
drain 4,6,4 down 6
sconce 6,6,4 south 2
drain 7,1,5 down 2
sconce 7,3,5 west 9
lamp 7,5,5 up 3
lamp 5,6,5 up 3
lamp 5,1,6 up 2
lamp 3,2,6 up 3
sconce 5,2,6 south 3
drain 6,2,6 down 4
lamp 5,3,6 up 2
lamp 6,4,6 up 2
lamp 3,5,6 up 1
sconce 4,5,6 north 6
sconce 6,5,6 north 5
drain 7,5,6 down 3
sconce 3,6,6 south 9
lamp 4,6,6 up 1
puddle 4,7,3 down 6
puddle 3,1,5 down 3
puddle 3,3,5 down 3
puddle 5,2,6 down 1
puddle 5,6,6 down 1

characters
explorer 5,6,6
robot 4,6,6
critter 5,7,6
explorer 6,1,7
robot 8,1,6
)";

// El zoo. Dos jaulas se abren solas al coger lo que tienen delante. Una llave está en el terrario, con túneles bajos entre las salas, y la otra se coge
// cruzando a nado el acuario.
const char* const kZooDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The zoo
tip: Some cages open by themselves when you take what is in front of them. One key is in the reptile house, and the other, behind the big fish tank.
seed: h66
gravity: yes
clever: yes
spider 1: route 3,1,9 2,1,8
hunter 2: route 5,1,8 6,1,9
guard 3: route 6,1,3 11,1,6 6,1,6

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |                   |   |                   |   |
+---+---+---+---+---+---+---+   +---+-=-+---+---+---+
|*  |               | 3         |              ^|   |
+   +   +   +---+   +   +   +   +   +---+   +   +   +
|   |   |*   a  |   D          ^|       |   |   |V  |
+   +   +---+---+   +   +   +   +   +   +   +   +   +
|   |               |           =   |    *      |   |
+   +   +---+---+   +   +---+   +   +   +---+   +   +
|   |               |   |   |   |  ^            |   |
+   +-D-+---+---+---+---+---+   +---+-=-+---+-=-+   +
|                                                K  |
+---+   +   +---+   +   +   +---+   +   +   +   +---+
|   |                                           |   |
+---+-:-+---+   +-:-+---+   +---+-:-+---+   +---+---+
|   |       &*  |       &T  |P      |      ^        |
+   +   +   +   +   +   +   +   +   +   +   +   +   +
|   | 1     |   : 2     |   D    K  :               |
+---+---+-:-+   +---+-:-+   +---+---+   +   +-=-+-=-+
|!             ^         S                  A   B   |
+---+   +   +---+   +   +---+   +   +---+   +---+   +
|   |                   |   |       |   |       =E  |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |       |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   =   |
+---+---+---+---+---+---+---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |b  |   |
+---+---+---+---+---+---+---+---+-=-+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |                               |   |   |
+---+---+---+   +---+---+   +---+---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+   +---+---+---+---+---+---+
|   |   |   |   |   |   |        *  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFF
FTTTTFFFSSSSF
FTTTTFFFSSSSF
FTTTTFFFSSSSF
FTTTTFFFSSSSF
FFFFFFFFFFFFF
FFFFFFFFFFFFF
FMMFMMFMMFFFF
FMMFMMFMMFFFF
FFFFFFFFFFFBB
FFFFFFFFFFFFB

walls 2
AAAAAAAAAAAAA
AAAAAAAASSSSA
AAAAAAAASSSSA
AAAAAAAASSSSA
AAAAAAAASSSSA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA

walls 3
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA
AAAAAAAAAAAAA

lights 1
.............
..xx.........
.............
..xx.........
..x..........
.............
.............
.............
.............
.............
.............

lights 2
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

lights 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 1
.............
........~~~~.
........~~~~.
........~~~~.
........~~~~.
.............
.............
.............
.............
.............
.............

water 2
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 1
.............
..nn.........
.............
..nn.........
..n..........
.............
.............
.............
.............
.............
.............

ceiling 2
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

sounds
birds 6,1,4 8
birds 11,1,7 8

signs
board 13,1,10 east Do not feed the animals. They have already eaten somebody

objects
tree 2,1,1 north 1
tree 3,1,1 south 5
tree 4,1,1 south 5
bush 5,1,1 north 1
tree 6,1,1 south 2
tree 8,1,1 north 2
bush 11,1,1 north 5
tree 12,1,1 east 3
tree 1,1,2 east 4
plant 5,1,2 east 2
tree 13,1,2 east 3
vine 9,2,2 east 6
plant 4,1,3 east 2
vase 5,1,3 west 4
tree 13,1,3 east 6
vine 9,2,3 east 2
vase 5,1,4 east 3
vine 9,1,4 east 4
vine 10,1,4 west 2
vine 12,1,4 east 2
picture 2,1,5 west 1
tree 6,1,5 west 7
vine 9,2,5 west 5
vine 12,2,5 south 6
bush 3,1,6 north 4
tree 5,1,6 north 4
tree 7,1,6 north 6
tree 11,1,6 north 2
bush 13,1,6 south 2
tree 3,1,7 south 4
tree 4,1,7 north 6
tree 8,1,7 south 6
crate 4,2,7 north 4
crate 7,2,7 north 5
barrel 10,2,7 north 3
barrel 11,2,7 east 5
tree 1,1,8 east 4
crate 3,1,8 north 6
barrel 6,1,8 north 1
bush 7,1,8 east 6
tree 13,1,8 east 1
tree 7,1,9 west 6
crate 8,1,9 south 1
crate 9,1,9 south 3
tree 1,1,10 north 1
bush 2,1,10 north 2
tree 9,1,10 north 1
mirror 13,1,10 east 6
barrel 8,2,10 south 4
tree 2,1,11 west 4
tree 4,1,11 north 3
tree 5,1,11 south 1
bush 6,1,11 south 1
bush 12,1,11 south 1
lamp 5,1,2 up 4
drain 2,1,3 down 2
sconce 9,1,3 west 1
lamp 12,1,3 up 1
lamp 12,2,3 up 1
lamp 2,1,4 up 2
lamp 5,1,4 up 2
lamp 10,1,4 up 6
drain 9,2,4 down 1
drain 4,1,5 down 3
sconce 11,1,5 south 1
outlet 12,2,5 east 2
lamp 2,1,9 up 7
sconce 5,1,9 south 2
lamp 6,1,9 up 8
lamp 8,1,9 up 9
drain 9,1,9 down 2
lamp 13,1,10 up 8
puddle 6,1,2 down 2
puddle 7,1,2 down 2
puddle 9,2,2 down 3
puddle 7,1,3 down 2
puddle 12,2,4 down 5
puddle 5,1,5 down 3
puddle 3,1,6 down 1
puddle 6,1,6 down 4
puddle 4,1,7 down 4
puddle 11,1,8 down 4
puddle 2,1,9 down 2
puddle 4,2,9 down 3
puddle 3,1,11 down 1
puddle 9,1,11 down 1

characters
robot 8,1,6
critter 3,1,10
explorer 3,1,6
robot 7,1,4
critter 4,1,7
)";

// El silo. Las galerías rodean el cohete. Se baja por las escaleras, con gas en el laboratorio y pasadizos bajos, y se sube con los códigos y la cuenta
// atrás en el montacargas, que solo llega hasta la salida si se le da a la palanca que hay junto a ellos.
const char* const kSiloDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# levers: the keys that are levers: pulling one opens its door from afar.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# gas: . clean air; g green, y yellow and v violet toxic gas: whoever breathes it without a mask loses hearts.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# falls: with 'yes', falling three floors or more hurts.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# R the idol: the exit opens when someone takes it, and then the clock runs down.
# escape: the seconds to get out with it; without this line, the game works them out.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# w a security camera on the ceiling: it calls every guard if it sees you.
# m a gas mask; if there is gas and no mask in the drawing, you carry it from the start.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The silo
tip: The launch codes are at the very bottom. Once you take them, there is little time to get out: leave the freight lift waiting for you.
seed: h67
gravity: yes
falls: yes
land: snow
clever: yes
levers: b
escape: 100
guard 1: route 6,5,2 4,5,6
guard 2: route 8,3,2 4,3,6
shooter 3: route 8,2,8 5,2,6 4,2,4

floor 1
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |a  |   |
+---+---+---+---+---+---+---+---+   +---+
|K          =           |   |   |   |   |
+   +   +   +   +---+   +---+---+   +---+
|R          A   |   |      h|   |   |   |
+   +   +   +   +---+   +---+---+   +---+
|        b  =           |   |    V  |   |
+---+---+---+---+   +---+---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+
|   |   |   |   |              ^|   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |*              |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+---+
|   |   |   |           |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+
|   |  ^D       |   |   |  h|   |   |   |
+---+---+---+   +---+   +---+---+---+---+
|   |   |   |           |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |     3      T  |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |*          |   |   |
+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   | 2 |   |   |
+---+---+---+---+---+---+---+   +---+---+
|   |   |   |                   |   |   |
+---+---+---+   +---+   +---+---+---+---+
|   |           |   |      h|   |   |   |
+---+---+---+   +---+   +---+---+---+---+
|   |   |   |    w      |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+
|   |   |   |   |  ^|   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |  ^|   |   |   |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+---+
|   |   |   |           |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+
|   |   D       |   |   |  h|   |   |   |
+---+   +---+   +---+   +---+---+---+---+
|   |!  |   |           |   |   |   |   |
+---+   +---+---+-D-+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+   +---+---+---+---+---+
|   |    *          |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |P    1  K  |   |   |   |   |
+---+---+---+   +   +   +---+---+---+---+
|   |   |   |           |   |   |   |   |
+---+   +---+-=-+-D-+-=-+---+---+---+---+
|   |   |   |           |   |   |  ^|   |
+---+   +---+   +---+   +---+---+   +---+
|   |           |   |      h|   |   |   |
+---+---+---+   +---+   +---+---+   +---+
|   |   |   |           |   |   |   |   |
+---+---+---+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+   +---+
|   |   |   |   |        *          |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |  ^|   |   |
+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |   Dm  |   |
+---+---+---+---+---+---+---+   +   +---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   B   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+

floor 7
+---+---+---+---+---+---+---+---+---+---+
|   |                               |   |
+---+   +   +---+   +   +   +---+---+---+
|           |   |           =       |   |
+   +   +   +---+---+   +   +   +   +   +
|                           D   |E  =   |
+   +   +   +   +   +---+   +---+-=-+   +
|                   |   |               |
+---+   +   +---+---+---+   +   +   +   +
|   |           |   |                   |
+---+   +   +   +---+   +   +---+   +   +
|                                       |
+   +   +---+   +   +   +   +   +---+   +
|       |   |                   |   |   |
+   +   +---+   +   +   +   +   +---+   +
|    S                                  |
+   +---+   +   +   +   +---+   +   +   +
|*                      |   |           |
+---+---+---+---+---+---+---+---+---+---+

walls 1
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM

walls 2
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM

walls 3
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSMSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS

walls 4
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSMSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS

walls 5
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSMSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS
SSSSSSSSSS

walls 6
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM
MMMMMMMMMM

walls 7
FFFFFFFFFF
FFFFFFFSSF
FFFFFFFSSF
FFFFFFFFFF
FFFFFFFFFF
FFFFFFFFFF
FFFFFFFFFF
FFFFFFFFFF
FFFFFFFFFF

lights 1
..........
..........
........x.
........x.
........x.
..........
..........
..........
..........

lights 2
..........
.xxx......
.x..x.....
..........
..........
..........
..........
..........
..........

lights 3
..........
..........
..........
..........
..........
..........
..........
..........
..........

lights 4
..........
..........
..........
..........
..........
..........
..........
..........
..........

lights 5
..........
..........
..........
..........
..........
..........
..........
..........
..........

lights 6
..........
..........
..........
..........
..........
..........
..........
..........
..........

lights 7
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 1
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 2
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 3
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 4
..........
..........
..........
..........
..........
..........
.g........
.gg.......
..........

gas 5
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 6
..........
..........
..........
..........
..........
..........
..........
..........
..........

gas 7
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 1
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 2
..........
..nn......
....n.....
..........
..........
..........
..........
..........
..........

ceiling 3
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 4
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 5
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 6
..........
..........
..........
..........
..........
..........
..........
..........
..........

ceiling 7
..........
..........
..........
..........
..........
..........
..........
..........
..........

sounds
machine 6,4,5 16
wind 6,7,5 8

signs
plaque 8,7,3 east Military zone. No entry

triggers
take 1,1,5 say Launch codes removed. The base is about to be sealed

objects
lamp 9,7,3 up 1
bush 5,7,1 north 6
tree 7,7,1 north 7
tree 9,7,1 south 7
vine 6,3,2 north 6
vine 7,3,2 south 4
bush 1,7,2 north 3
bush 3,7,2 east 4
crate 9,1,3 north 3
vine 8,3,3 east 5
barrel 2,4,3 north 1
crate 8,6,3 west 6
tree 1,7,3 west 7
tree 5,7,3 north 4
tree 6,7,3 south 4
barrel 2,1,4 north 1
barrel 9,1,4 west 3
crate 2,2,4 east 1
crate 4,2,4 north 3
crate 5,2,4 south 3
vine 4,3,4 north 4
barrel 6,3,4 north 5
vine 7,3,4 north 2
vine 2,5,4 east 5
vase 6,5,4 east 4
bush 1,7,4 west 1
tree 4,7,4 south 4
tree 10,7,4 east 3
crate 1,1,5 west 2
crate 6,1,5 west 6
barrel 9,1,5 east 5
barrel 2,2,5 south 6
crate 6,2,5 west 2
barrel 6,3,5 west 3
barrel 2,4,5 west 5
barrel 4,4,5 east 1
barrel 6,4,5 east 2
vine 2,5,5 west 2
barrel 4,5,5 east 6
vine 6,5,5 west 4
tree 4,7,5 east 3
bush 6,7,5 north 3
bush 8,7,5 south 1
bush 10,7,5 east 4
barrel 2,1,6 south 6
crate 3,1,6 south 1
barrel 8,1,6 north 6
vine 4,4,6 west 6
bush 3,7,6 south 1
bush 8,7,6 north 3
tree 10,7,6 east 7
vase 5,4,7 west 2
tree 1,7,7 west 3
tree 4,7,7 west 7
tree 8,7,7 east 3
crate 5,1,8 west 6
crate 6,1,8 north 2
crate 7,1,8 north 1
crate 7,2,8 north 2
barrel 2,4,8 west 4
vase 4,4,8 south 5
bush 1,7,8 west 6
bush 3,7,8 north 2
tree 7,7,8 south 4
tree 4,7,9 south 3
tree 5,7,9 south 7
tree 9,7,9 south 7
lamp 5,2,2 up 1
sconce 6,3,2 west 2
outlet 8,3,2 north 6
lamp 4,5,2 up 2
lamp 5,5,2 up 3
drain 6,5,2 down 4
lamp 8,3,3 up 8
lamp 2,5,3 up 3
lamp 6,1,4 up 1
lamp 4,3,4 up 2
outlet 5,3,4 south 2
sconce 7,3,4 south 1
sconce 8,3,4 south 2
lamp 4,4,4 up 8
lamp 4,5,4 up 2
outlet 5,5,4 south 2
lamp 2,1,5 up 1
lamp 9,1,5 up 6
lamp 6,2,5 up 3
lamp 3,3,5 up 7
lamp 6,3,5 up 3
lamp 3,4,5 up 2
sconce 6,4,5 west 1
lamp 2,5,5 up 1
lamp 3,5,5 up 1
lamp 6,5,5 up 5
sconce 8,6,5 east 3
lamp 3,1,6 up 3
drain 4,1,6 down 4
sconce 5,1,6 north 1
drain 6,1,6 down 6
sconce 2,4,6 west 3
drain 5,4,6 down 6
drain 6,4,6 down 1
sconce 8,1,7 east 3
sconce 5,2,7 east 2
lamp 2,4,7 up 1
outlet 5,5,7 west 2
outlet 5,1,8 south 2
drain 6,1,8 down 2
lamp 7,1,8 up 9
sconce 5,2,8 west 1
sconce 5,3,8 south 4
outlet 2,4,8 south 6
drain 3,4,8 down 6
drain 7,5,8 down 4
lamp 8,5,8 up 3
puddle 5,7,1 down 6
puddle 8,3,2 down 1
puddle 4,5,2 down 4
puddle 5,7,2 down 5
puddle 2,2,3 down 1
puddle 4,5,3 down 5
puddle 2,7,3 down 2
puddle 9,1,4 down 4
puddle 4,2,4 down 2
puddle 3,7,4 down 5
puddle 3,1,5 down 6
puddle 3,5,5 down 4
puddle 5,1,6 down 2
puddle 6,3,6 down 6
puddle 2,7,6 down 3
puddle 6,7,6 down 3
puddle 7,7,6 down 6
puddle 5,5,7 down 3
puddle 9,5,7 down 1
puddle 5,1,8 down 6
puddle 6,2,8 down 4
puddle 2,4,8 down 4
puddle 4,7,9 down 4

characters
robot 8,1,6
critter 8,6,3
explorer 6,2,5
robot 5,5,3
critter 6,4,4
explorer 2,7,3
)";

// El volcán, que cierra el nivel. Por el borde del cráter se cogen los cristales; en las cuevas están el lanzacohetes y la palanca que abre el pozo; y
// abajo, el coloso, entre pilares y brasas.
const char* const kVolcanoDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# < > ^ v in a wall: a nail trap, and where it shoots.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# boss 1: like guard 1, but much tougher. The exit is closed until it falls.
# levers: the keys that are levers: pulling one opens its door from afar.
# ground: . cool, ~ red hot: standing on it burns.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# X an axe, Z a plasma rifle, J a rocket launcher. The ammunition is for these too, and a rocket brings down cracked walls.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
name: The volcano
tip: Whatever lives in the crater guards the way out. Get the rocket launcher before you go down, and keep the pillars between you and it.
seed: h68
gravity: yes
land: jungle
clever: yes
levers: b
guard 1: route 10,2,9 10,2,4
shooter 2: route 11,3,10 5,3,10 5,3,4
boss 3: route 10,1,6 4,1,6

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |            !   !          |   |   |
+---+---+---+   +   +   +---+   +   +   +---+---+
|   |   |!              |   |            !  |   |
+---+---+   +   +---+   +---+   +---+   +   +---+
|   |   |       |   |           |   |       |   |
+---+---+   +   +---+   +   +   +---+   +   +---+
|   |   |    !             B V        3         |
+---+---+   +   +---+   +   +   +---+   +   +-D-+
|   |   |       |   |           |   |       |   |
+---+---+   +   +---+   +---+   +---+   +   +   +
|   |   |K              |   |            K  |E  |
+---+---+---+   +   +   +---+   +   +   +---+---+
|   |   |   |        !   *              |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |               |   |   |   |   |   |   |   |
+---+   +   +---+   +---+---+---+---+---+---+---+
|*          |   |T ^|   |   |   |   |   |   |   |
+   +   +   +---+---+---+---+---+---+---+---+---+
|       |       |   |P  |   |    b      |   |   |
+   +   +   +   +---+   +---+   +---+   +---+---+
|               >               |   |   |   |   |
+   +---+   +   +   +---+---+   +---+   +---+---+
|   |   |       =   |   |   |   |   |K  |   |   |
+   +---+---+   +   +---+---+   +---+   +---+---+
|               D   |   |               |   |   |
+---+   +   +   +   +---+---+   +---+   +---+---+
|           |   =   |   |   |   |   |   |   |   |
+---+   +   +   +   +---+---+   +---+   +---+---+
|   |           >               |   | 1    ^|   |
+---+   +   +---+---+   +   +---+---+   +---+---+
|           |   |   |   |J              |   |   |
+   +   +---+---+---+   +---+---+---+---+---+---+
|       |   |   |   |!  |   |   |   |   |   |   |
+   +   +---+   +---+---+---+---+---+---+---+---+
|S              |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |            K              |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |*  |   |   |   |   |   |*  |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |         2      H          |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS

walls 2
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS
FFFFSSSSSSSS

walls 3
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

lowered 1
............
............
...1111111..
..1.11.11.1.
...1..11.11.
..1111.11111
..1..1.1..11
...11..1.11.
...1111111..
............
............

lowered 2
............
............
............
.....12..1..
.........1..
............
.........2..
.....11..1..
............
.....1......
............

corners
.. .. .. .. .. .. .. .. .. .. .. .. ..
.. .. .. .. .. .. .. .. .. .. .. .. ..
.. .. .. yy nn .. ja pa .. .. ay .. ..
.. .. yu cf .. .. .. .. .. .. xe bt ..
.. .. ej .. .. .. .. .. .. .. .. uj ..
.. .. aj .. .. .. .. .. .. .. .. yj ..
.. .. ap .. .. .. .. .. .. .. .. .. ..
.. .. ep .. .. .. .. .. .. .. .. up ..
.. .. .. bu .. .. .. .. .. .. qp .. ..
.. .. .. xb nl hx jy py rx ll aa .. ..
.. .. .. .. .. .. .. .. .. .. .. .. ..
.. .. .. .. .. .. .. .. .. .. .. .. ..

lights 1
............
............
...-------..
..----.----.
..--.---.--.
..----------
..--.---.---
..----.----.
...-------..
............
............

lights 2
............
............
............
............
............
............
............
............
............
............
............

lights 3
............
............
............
............
............
............
............
............
............
............
............

ground 1
............
............
...~.~...~..
............
............
..~.........
............
............
...~...~.~..
............
............

ground 2
............
............
............
.....~...~..
.......~....
............
.........~..
......~.....
............
............
............

ground 3
............
......~.~...
............
............
..........~.
............
............
............
............
.......~....
............

sounds
wind 5,3,6 8

triggers
fall 10,1,6 say The mountain goes quiet

objects
tree 3,2,1 north 1
vase 5,2,1 east 2
tree 3,2,2 east 8
crate 8,3,2 south 5
barrel 8,1,3 north 4
barrel 9,1,3 north 2
tree 2,2,3 east 8
tree 4,2,3 east 1
vase 6,2,3 north 1
vase 9,2,3 north 3
vine 3,1,4 north 5
barrel 5,1,4 south 4
vine 9,1,4 south 2
barrel 8,2,4 east 3
vine 4,1,5 east 4
barrel 6,1,5 west 4
barrel 7,1,5 north 2
vase 8,1,5 east 1
vine 11,1,5 east 6
bush 1,2,5 west 3
vine 10,2,5 west 2
crate 5,3,5 east 4
vine 9,1,6 south 2
tree 2,2,6 north 1
vine 5,2,6 east 6
vine 4,1,7 east 3
vine 8,1,7 east 3
barrel 10,1,7 west 2
tree 3,2,7 east 8
tree 4,2,7 west 8
vine 3,1,8 west 6
barrel 5,1,8 north 3
vine 9,1,8 north 5
tree 2,2,8 west 8
barrel 10,2,8 west 4
vase 11,2,8 north 6
crate 5,3,8 west 5
vase 9,1,9 south 2
tree 1,2,9 north 8
tree 3,2,9 south 8
vine 6,2,9 east 6
vine 7,2,9 west 2
bush 1,2,10 west 1
bush 2,2,10 east 4
bush 4,2,10 east 1
barrel 6,3,10 north 4
tree 2,2,11 south 8
bush 4,2,11 south 3
lamp 5,2,1 up 1
sconce 5,1,3 north 4
lamp 7,1,3 up 5
sconce 10,1,3 north 4
lamp 4,1,4 up 5
sconce 6,1,4 east 6
outlet 11,1,4 east 1
lamp 8,2,4 up 1
sconce 10,2,4 east 1
lamp 10,1,5 up 4
lamp 11,1,5 up 5
sconce 5,2,5 east 8
lamp 8,2,5 up 2
lamp 4,1,6 up 5
outlet 5,1,6 south 5
lamp 8,1,6 up 6
lamp 5,2,6 up 6
lamp 7,2,6 up 2
drain 3,1,7 down 2
lamp 8,1,7 up 6
sconce 11,1,7 east 5
lamp 12,1,7 up 5
outlet 8,2,7 east 1
outlet 3,1,8 south 5
lamp 6,1,8 up 5
drain 8,1,8 down 1
sconce 5,2,8 south 3
lamp 6,2,8 up 9
lamp 6,1,9 up 6
sconce 6,2,9 west 1
lamp 6,2,10 up 3
puddle 8,1,5 down 4
puddle 11,1,5 down 6
puddle 1,2,5 down 6
puddle 8,2,7 down 4
puddle 10,1,8 down 4
puddle 7,2,9 down 5

characters
critter 5,2,5
explorer 3,2,2
robot 8,2,3
critter 4,2,6
explorer 10,2,9
)";

// La acería. El metal fundido se cruza en plataformas, por dos canales que se ven uno desde el otro, y alguien vuela sobre el primero. Cada diana se
// ve por una ventana: una abre la escalera, y la otra, que está fuera, sobre el patio, el balcón de la salida.
const char* const kSteelworksDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# flyer 1: like guard 1, but it also flies up and down the shaft of a freight lift, and shoots through it.
# levers: the keys that are levers: pulling one opens its door from afar.
# targets: the levers that are targets: a shot from afar works too.
# platform: a platform that comes and goes between those two cells (column, floor, row), over burning ground or a pond.
# ground: . cool, ~ red hot: standing on it burns.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
name: The steelworks
tip: Wait for each platform, and don't step off halfway. The targets open the gates: shoot them as you go by.
seed: h69
gravity: yes
clever: yes
levers: a b
targets: a b
flyer 1: route 11,1,4 6,1,4
guard 2: route 6,2,4 6,2,2 12,2,2 12,2,4
platform: 5,1,5 11,1,5
platform: 11,1,6 5,1,6
platform: 11,2,6 5,2,6

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|*          |   |!  |   |   |   |   |   |   |   |   |
+   +   +   +---+   +---+---+---+---+---+---+---+---+
|   |    P  |            *  |   |   |  ^     !  |   |
+   +---+   +   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |a      |   |   |   |   |
+   +---+   +   +---+---+---+-:-+---+---+---+-A-+---+
|           |   |                     1     |   |   |
+   +   +   +   +   +   +   +   +   +   +   +   +---+
|       |   =                                   |   |
+---+   +   +   +-:-+-:-+-:-+-:-+-:-+-:-+-:-+   +---+
|   |       D                                   |   |
+---+   +   +   +---+---+---+   +---+---+---+   +---+
|       |   |   |   |   |   |*  |   |   |   |   |   |
+   +   +   +   +---+---+---+---+---+---+---+   +---+
|S          =    K  |   |   |   |   |!       T  |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |E  |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |                           |   |
+---+---+---+   +---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |*      |   |   |   |   |
+---+---+---+-B-+---+   +---+---+-D-+---+---+   +---+
|   |b  |   :   |   | 2                         |   |
+---+---+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |                                   |   |
+---+---+---+   +---+---+   +---+---+---+---+---+---+
|   |   |   =   |   |   |K  |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+---+---+---+
|   |   |   |            *  |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFMMMMMMMMMM
FFFMMMMMMMMMM
FFFMMMMMMMMMM
FFFSSSSSSSSSM
FFFSSSSSSSSSM
FFFSSSSSSSSSM
FFFMMMMMMMMMM
FFFMMMMMMMMMM

walls 2
AAAAMMMMMMMMM
AAAAMTTTTTTTM
AAAAMTTTTTTTM
AAAMMTTTTTTTM
AAAMMMMMMMMMM
AAAMMMMMMMMMM
AAAMMMMMMMMMM
AAAMMMMMMMMMM

ground 1
.............
.............
.............
....~~~~~~~..
....~~~~~~~..
....~~~~~~~..
.............
.............

ground 2
.............
.............
.............
.............
.............
.............
.............
.............

water 1
.............
.............
.............
.............
.............
.............
.............
.............

water 2
.............
.............
.............
.............
.............
....xxxxxxx..
.............
.............

sounds
machine 4,1,4 8
machine 10,2,4 8

objects
barrel 12,1,5 east 2
crate 12,1,4 east 4
crate 9,2,4 south 3
barrel 12,2,4 east 2
sconce 4,1,4 west 1
sconce 12,1,6 east 1
tree 2,1,1 north 7
tree 3,1,1 east 3
crate 7,1,2 south 2
crate 4,2,2 east 6
barrel 8,1,3 north 3
barrel 9,1,3 south 4
tree 1,1,4 west 3
bush 2,1,4 north 1
tree 3,1,4 east 3
barrel 4,2,6 west 2
bush 2,1,7 east 1
crate 12,1,7 west 4
barrel 7,2,7 south 1
tree 2,1,8 south 5
tree 3,1,8 south 5
barrel 12,1,8 south 6
barrel 4,2,8 west 1
crate 5,2,8 south 2
crate 7,2,8 east 4
sconce 5,1,1 north 1
sconce 6,1,2 north 3
outlet 12,1,2 north 1
sconce 6,2,2 west 1
sconce 9,2,2 south 9
sconce 11,2,2 south 2
lamp 12,2,2 up 3
drain 4,1,3 down 1
lamp 9,1,3 up 6
outlet 6,2,3 west 3
sconce 12,2,3 east 3
lamp 7,1,4 up 5
lamp 4,2,4 up 8
lamp 7,2,4 up 7
drain 9,2,4 down 2
drain 10,2,4 down 4
lamp 4,2,5 up 1
lamp 4,1,6 up 4
lamp 9,1,6 up 7
sconce 11,1,6 south 2
lamp 4,2,6 up 4
lamp 5,2,6 up 3
lamp 6,2,6 up 9
sconce 9,2,6 north 3
lamp 11,2,6 up 5
drain 12,1,7 down 2
sconce 10,1,8 west 1
lamp 12,1,8 up 1
lamp 4,2,8 up 5
sconce 6,2,8 south 4
puddle 12,1,2 down 5
puddle 12,1,3 down 4
puddle 4,2,3 down 2
puddle 6,2,3 down 2
puddle 3,1,4 down 6
puddle 4,1,5 down 4
puddle 2,1,8 down 2

characters
explorer 4,1,3
robot 12,1,5
critter 8,2,4
)";

// La catedral. La llave está en la cripta: a pie se va por el pasillo de la araña y, por el lago, en una balsa y sin hacer ruido. Abre el campanario,
// con un montacargas hasta arriba; desde allí se le da a la diana que hay sobre el tejado, que abre la otra torre. La nave es de dos plantas, con
// el triforio alrededor: desde arriba se ve, y se le puede disparar, a quien hace la ronda.
const char* const kCathedralDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# flyer 1: like guard 1, but it also flies up and down the shaft of a freight lift, and shoots through it.
# levers: the keys that are levers: pulling one opens its door from afar.
# targets: the levers that are targets: a shot from afar works too.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# platform: a platform that comes and goes between those two cells (column, floor, row), over burning ground or a pond.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# ceiling: h is the upper part of a tall room: just air where there is no way in, and a balcony where there is.
# stairs: which way they go up from that cell: > < ^ v as on the map. The cell above has no floor, and they come out beyond it.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
name: The cathedral
tip: The key is down in the crypt, across the lake. Then go up the bell tower: the target over the roof opens the other one.
seed: h70
gravity: yes
clever: yes
levers: b
targets: b
spider 1: route 10,1,3 5,1,3 5,1,8 10,1,8
guard 2: route 9,2,6 11,2,6 11,2,3 7,2,3 7,2,8 9,2,8
flyer 3: route 10,4,4 10,4,7 6,4,7 6,4,4
platform: 10,1,5 6,1,5

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |    !                1     |   |
+---+---+---+---+   +---+-:-+---+-:-+---+   +---+
|   |   |   |   |   |                   |   |   |
+---+---+---+---+   +   +   +   +   +   +   +---+
|   |   |   |   |a                             ^|
+---+---+---+---+   +   +   +   +   +   +   +---+
|   |   |   |   |   |                   |   |   |
+---+---+---+---+   +   +   +   +   +   +   +---+
|   |   |   |   |   |                   |   |   |
+---+---+---+---+   +---+-:-+---+-:-+---+   +---+
|   |   |   |   |            *           K  |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|*              |   |   |   |   |   |   |   |   |
+   +---+   +   +---+---+---+---+---+---+---+---+
|   |   |       |   |   |   |   |   |   |   |   |
+   +---+   +   +---+---+-=-+---+-=-+---+-=-+---+
|           |   =                        *  |   |
+   +   +   +   +   +---+   +---+   +---+   +---+
|               |   |   |   |   |   |   |   |   |
+   +   +   +   +   +---+   +---+   +---+   +---+
|               D                               |
+---+---+   +   +   +   +   +   +   +   +   +---+
|               |                 2         |   |
+   +   +   +   +   +---+   +---+   +---+   +---+
|               =   |   |   |   |   |   |   |   |
+   +   +---+   +   +---+   +---+   +---+   +---+
|       |   |   |                           |   |
+   +   +---+   +---+-A-+-=-+---+-D-+---+-=-+---+
|S              |  h    |   |   |T   P  |   |   |
+   +   +   +   +---+---+---+---+---+---+---+---+
|               |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+-=-+---+-=-+---+-=-+---+---+
|   |   |   |   |                           |   |
+---+---+---+---+   +---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+   +---+
|   |   |   |   =   |   |   |!  |   |   |!  |   |
+---+---+---+---+   +---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |K  |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+   +---+---+   +---+
|   |   |   |   |                        *  |   |
+---+---+---+---+   +---+-=-+---+-=-+---+-=-+---+
|   |   |   |   |  h|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |  ^|   |   |   |   |   |   |   |
+---+---+---+---+-B-+---+---+---+---+---+---+---+
|   |   |   |   |                        *  |   |
+---+---+---+---+   +   +   +   +   +   +   +---+
|   |   |   |   |                     3     |   |
+---+---+---+---+   +   +   +---+   +   +   +---+
|   |   |   |   |           |   |           |   |
+---+---+---+---+   +   +   +---+   +   +   +---+
|   |   |   |   |           |   |           |   |
+---+---+---+---+   +   +   +---+   +   +   +---+
|   |   |   |   |                           |   |
+---+---+---+---+   +   +   +   +   +   +   +---+
|   |   |   |   |                        K  |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |  h|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |E  |   |   |   |   |   |   |   |
+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |b  |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |       |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS

walls 2
FFFFFFFFFFFF
FFFFCFFFFFFF
FFFFCCCCCCCF
FFFFCCCCCCCF
FFFFCCCCCCCC
FFFFCCCCCCCF
FFFFCCCCCCCF
FFFFCCCCCCCF
FFFFCCFFCCFF
FFFFFFFFFFFF

walls 3
AAAAAAAAAAAA
AAAACAAAAAAA
AAAACCCCCCCA
AAAACCCCCCCA
AAAACCCCCCCA
AAAACCCCCCCA
AAAACCCCCCCA
AAAACCCCCCCA
AAAACAAAAAAA
AAAAAAAAAAAA

walls 4
AAAAAAAAAAAA
AAAACAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAACAAAA
AAAAAAACAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAACAAAAAAA
AAAAAAAAAAAA

walls 5
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

vaults 1
............
............
....vvvvvvv.
....vvvvvvv.
....vvvvvvv.
....vvvvvvv.
....vvvvvvv.
....vvvvvvv.
............
............

vaults 2
............
............
....vvvvvvv.
....v.....v.
....v..v..vv
....v..v..v.
....v.....v.
....vvvvvvv.
............
............

vaults 3
............
............
....vvvvvvv.
....v.vvv.v.
....vvvvvvv.
....vvvvvvv.
....v.vvv.v.
....vvvvvvv.
............
............

water 1
............
............
............
.....-----..
.....-----..
.....-----..
.....-----..
............
............
............

water 2
............
............
............
............
............
............
............
............
............
............

water 3
............
............
............
............
............
............
............
............
............
............

water 4
............
............
............
............
............
............
............
............
............
............

water 5
............
............
............
............
............
............
............
............
............
............

ceiling 3
............
............
....hhhhhhh.
....h.hhh.h.
....hhhhhhh.
....hhhhhhh.
....h.hhh.h.
....hhhhhhh.
............
............

stairs 4
............
....^.......
............
............
............
............
............
............
............
............

sounds
dripping 7,1,5 8
birds 3,2,9 8
bell 6,5,9 16 sometimes

signs
plaque 5,2,8 south The crypt is closed to visitors

triggers
take 5,1,5 sound 5,5,2 bell

objects
statue 8,4,4 south 1
statue 8,4,7 north 2
tombstone 8,1,3 down 1
tombstone 6,1,8 down 3
tombstone 10,1,8 down 4
tombstone 5,1,4 down 2
sconce 5,1,6 west 2
statue 5,2,4 west 3
barrel 9,2,9 west 1
sconce 10,2,9 south 1
tree 2,2,1 north 7
bush 3,2,1 north 2
tree 3,2,2 west 5
bush 4,2,2 east 4
vine 6,1,3 south 6
tree 2,2,3 north 2
tree 4,2,3 west 6
armor 5,2,3 north 6
banner 8,2,3 north 5
armor 11,2,3 east 2
armor 9,3,3 north 4
tree 4,2,4 east 5
banner 7,2,4 east 5
armor 9,2,4 west 3
crate 11,4,4 east 3
armor 8,2,5 north 4
armor 10,2,5 north 1
armor 8,3,5 west 2
barrel 11,3,5 west 1
tree 1,2,6 north 7
bush 4,2,6 east 2
banner 6,2,6 south 3
armor 10,2,6 south 4
barrel 11,4,6 east 4
vine 6,1,7 west 2
vine 8,1,7 south 3
bush 1,2,7 west 6
tree 3,2,7 south 4
barrel 7,2,7 east 6
armor 11,2,7 west 4
vine 5,1,8 west 3
vine 9,1,8 south 6
tree 2,2,8 east 1
bush 4,2,8 west 1
barrel 5,3,8 west 2
armor 10,3,8 south 2
banner 10,2,9 east 5
tree 2,2,10 south 2
bush 4,2,10 south 5
sconce 8,1,3 south 1
lamp 10,1,3 up 1
drain 11,1,3 down 3
lamp 8,2,3 up 4
lamp 6,3,3 up 3
lamp 7,3,3 up 3
lamp 8,3,3 up 1
drain 10,3,3 down 6
lamp 11,3,3 up 3
drain 7,2,4 down 4
sconce 11,2,4 east 8
outlet 12,1,5 south 5
lamp 8,2,5 up 2
sconce 12,2,5 east 9
lamp 8,3,5 up 2
lamp 10,1,6 up 1
sconce 8,2,6 south 1
lamp 11,3,6 up 1
sconce 5,1,7 west 2
sconce 11,2,7 east 9
lamp 5,3,7 up 2
sconce 5,1,8 south 2
drain 11,1,8 down 5
lamp 5,2,8 up 8
drain 5,3,8 down 1
drain 10,2,9 down 6
puddle 11,2,3 down 6
puddle 6,3,3 down 3
puddle 5,2,4 down 6
puddle 11,3,4 down 1
puddle 11,3,5 down 2
puddle 9,2,6 down 5
puddle 11,2,6 down 6
puddle 5,2,7 down 1
puddle 5,4,7 down 3
puddle 11,4,8 down 5
lamp 9,3,4 up 3

characters
robot 9,3,8
critter 4,2,8
explorer 3,2,9
robot 2,2,8
critter 2,2,10
explorer 7,4,4
)";

// La casa encantada. Funciona toda con disparadores: las paredes se abren al pasar por ciertas celdas y al coger la llave, y los de dentro no
// salen hasta que se coge algo o se vuelve de la bodega. El espectro, al caer, abre el armario del corazón.
const char* const kHauntedDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# wraith 1: like guard 1, but it can only be seen in the mirrors and the puddles.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
name: The haunted house
tip: There is a light in the attic, and no stairs that go up to it. Walk around: the house opens its own walls. And whatever you take, the owners will notice.
seed: h71
gravity: yes
music: doom
clever: yes
guard 1: route 9,3,3 10,3,5 3,3,5 10,3,5
wraith 2: route 7,2,5 7,2,7 5,2,8 3,2,7 5,2,6 7,2,7 9,2,6
spider 3: route 3,1,5 10,1,5 10,1,8 3,1,8

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |  A !  :      ^                |   |   |
+---+---+   +---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |   |   |*  |   |   |   |   |
+---+---+   +---+---+---+---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+   +---+---+
|   |   | 3                             |   |   |
+---+---+   +---+---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+   +---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+   +---+   +---+   +---+---+
|   |   |K                              |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |       |   |               |   |       |   |
+---+   +---+---+---+---+---+---+---+---+   +---+
|       |       |   |       |    T     ^|*      |
+   +   +   +   +   +   +   +   +   +   +   +   +
|       |          ^|       |   |       =       |
+   +   +   +---+   +   +   +   +   +   +---+   +
|       =           |       |           |       |
+   +---+   +   +---+-&-+-=-+-=-+-&-+---+   +   +
|       |       |H  &     2 |           |       |
+---+   +-D-+---+---+   +   +   +   +   +   +   +
|   |   |           |       |           =   |   |
+---+   +   +---+   +   +   +   +---+---+   +---+
|       =   |   |   D       D           |   |   |
+   +   +   +---+   +   +   +   +   +   +   +---+
|       |           |       |        *  |       |
+   +   +---+-=-+---+-D-+---+---+-=-+---+   +   +
|                                               |
+   +---+   +   +---+   +---+   +   +   +---+   +
|               |               |               |
+   +   +---+   +   +   +   +   +---+   +   +   +
|       |   |                   |   |           |
+---+   +---+   +   +   +   +   +---+   +   +---+
|   |               |S      |               |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+-=-+---+-=-+---+---+---+
|   |   |a      |  ^&    P  |           |   |   |
+---+---+   +   +---+   +   +   +---+   +---+---+
|   |   =       &   |   |   D     1     |   |   |
+---+---+   +   +---+   +   +   +   +   +---+---+
|   |   |       |   |       |           |   |   |
+---+---+---+-D-+---+-D-+---+---+---+   +---+---+
|   |   |                               |   |   |
+---+---+---+-D-+---+   +---+---+-D-+---+---+---+
|   |   |           |       |           |   |   |
+---+---+   +   +   +   +   +   +   +   +---+---+
|   |   |           D!  |   D           =   |   |
+---+---+   +   +   +   +   +   +---+   +---+---+
|   |   |*          |       |        K  |   |   |
+---+---+---+-=-+---+-=-+---+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |               |   |   |   |   |
+---+---+---+---+   +   +---+   +---+---+---+---+
|   |   |   |   |       |   |   =   |   |   |   |
+---+---+---+---+   +   +---+   +---+---+---+---+
|   |   |   |   |               |   |   |   |   |
+---+---+---+---+---+   +   +---+---+---+---+---+
|   |   |   |   |               |   |   |   |   |
+---+---+---+---+   +---+   +   +---+---+---+---+
|   |   |   |   |   |   |       |   |   |   |   |
+---+---+---+---+   +---+   +   +---+---+---+---+
|   |   |   |   =   |           |   |   |   |   |
+---+---+---+---+   +   +---+   +---+---+---+---+
|   |   |   |   |    E          |   |   |   |   |
+---+---+---+---+---+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS
SSSSSSSSSSSS

walls 2
FFFFFFFFFFFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFWWWWWWWWFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF
FFFFFFFFFFFF

walls 3
AAAAAAAAAAAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAWWWWWWWWAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

walls 4
AAAAAAAAAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAWWWWAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA
AAAAAAAAAAAA

lights 1
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx

lights 2
xxxxxxxxxxxx
xx........xx
xx........xx
xx........xx
xx........xx
xx........xx
xx........xx
xx........xx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx
xxxxxxxxxxxx

lights 3
............
............
............
............
............
..xxx.......
..xxx.......
..xxx.......
............
............
............
............

lights 4
............
............
............
............
............
............
............
............
............
............
............
............

sounds
clock 6,2,5 8
wind 6,4,7 8

signs
board 7,2,9 north For sale. The owners are still inside
note 4,2,2 north We have locked the cellar. The key is in the nursery, with the toys

triggers
step 6,2,8 say Come in. Nobody has lived here for a hundred years
step 6,2,8 sound 6,2,5 bell
step 3,2,5 open 9,2,4 south
step 3,2,5 say In the library, a wall has just moved
take 3,3,2 open 4,3,3 east
take 3,3,2 appear 9,3,3
take 3,3,2 say That is not yours
take 10,2,8 appear 7,2,5
take 10,2,8 sound 7,2,5 thunder
take 8,1,3 appear 3,1,5
take 3,1,8 appear 3,1,5
take 3,3,8 appear 9,3,3
take 3,3,8 sound 9,3,3 thunder
take 11,2,2 appear 7,2,5
step 10,1,2 open 6,2,4 south
step 10,1,2 open 5,3,2 east
step 10,1,2 appear 7,2,5
step 10,1,2 say Upstairs there is a door that was not there before
fall 7,2,5 open 5,2,5 east
step 5,4,2 say Leaving so soon?

objects
mirror 6,2,6 west 2
mirror 7,2,6 east 5
armor 6,2,8 west 1
armor 7,2,8 east 2
mirror 10,2,7 east 3
puddle 4,2,5 down 2
mirror 3,3,5 west 4
mirror 10,3,5 east 1
lamp 6,2,6 up 7
lamp 9,2,8 up 8
lamp 5,3,5 up 7
lamp 8,3,5 up 9
lamp 6,4,5 up 7
lamp 7,4,8 up 8
statue 5,3,8 south 1
tree 8,2,12 south 7
tree 2,2,9 south 7
tree 10,2,12 south 7
tree 2,2,11 east 7
tree 11,2,10 north 7
tree 1,2,8 west 7
tombstone 4,2,12 down 2
tombstone 2,2,12 down 5
tombstone 3,2,12 down 1
tombstone 10,2,11 down 4
tombstone 11,2,12 down 3
tombstone 11,2,11 down 6
tombstone 12,2,3 down 1
tombstone 1,2,4 down 4
tree 3,2,1 east 4
tree 5,2,1 west 5
bush 6,2,1 north 1
tree 8,2,1 east 5
tree 11,2,1 east 5
vase 4,1,2 south 6
barrel 5,1,2 north 1
bush 2,2,2 east 1
shelf 5,2,2 north 6
picture 7,2,2 north 3
shelf 8,2,2 north 4
mirror 10,2,2 north 5
bush 11,2,2 west 5
shelf 6,3,2 north 3
shelf 8,3,2 north 3
picture 5,4,2 north 1
barrel 8,1,3 east 1
tree 1,2,3 west 6
shelf 3,2,3 west 2
shelf 4,2,3 south 6
shelf 7,2,3 east 6
tree 12,2,3 east 5
picture 10,3,3 east 2
crate 5,4,3 west 3
shelf 6,2,4 west 1
crate 10,2,4 south 4
bush 12,2,4 east 1
shelf 8,3,4 south 3
crate 9,3,4 south 6
shelf 10,3,4 east 3
shelf 7,4,4 north 3
barrel 3,1,5 west 4
barrel 6,1,5 north 5
vine 10,1,5 east 6
shelf 5,2,5 west 1
shelf 7,3,5 north 5
vine 3,1,6 west 5
vine 6,1,6 east 3
vine 8,1,6 east 3
tree 2,2,6 east 7
crate 3,2,6 west 6
picture 8,2,6 west 4
shelf 9,2,6 south 2
tree 12,2,6 south 6
picture 8,4,6 east 7
tree 1,2,7 north 1
shelf 3,3,7 west 3
mirror 9,3,7 south 3
shelf 8,4,7 east 4
vine 4,1,8 south 1
vine 6,1,8 south 2
vine 8,1,8 south 4
tree 2,2,8 east 1
bush 11,2,8 west 6
crate 8,3,8 west 5
shelf 8,4,8 south 6
tree 1,2,9 west 3
tree 3,2,9 north 1
tree 8,2,9 north 1
tree 10,2,9 north 7
tree 1,2,10 west 3
tree 2,2,10 north 4
tree 4,2,10 east 3
tree 5,2,10 north 2
tree 8,2,10 east 4
tree 1,2,11 west 3
tree 8,2,11 east 2
tree 10,2,11 west 6
bush 4,2,12 south 3
bush 8,2,12 west 3
sconce 3,1,2 west 5
outlet 6,1,2 south 4
drain 8,1,2 down 6
lamp 3,2,2 up 1
lamp 6,2,2 up 5
lamp 7,3,2 up 3
lamp 10,3,2 up 1
lamp 6,4,2 up 8
lamp 6,2,3 up 8
sconce 8,2,3 east 1
sconce 9,2,3 west 3
sconce 6,3,3 west 2
lamp 9,3,3 up 5
sconce 6,4,3 east 3
lamp 10,2,4 up 3
sconce 3,3,4 south 9
sconce 6,3,4 west 3
sconce 5,4,4 west 1
lamp 7,4,4 up 1
outlet 5,1,5 south 3
drain 9,1,5 down 4
sconce 9,3,5 north 3
lamp 7,4,5 up 3
sconce 4,2,6 north 1
lamp 10,2,6 up 1
lamp 4,3,6 up 5
sconce 8,3,6 west 3
sconce 6,1,7 west 5
lamp 10,1,7 up 4
lamp 6,2,7 up 1
lamp 3,3,7 up 4
sconce 6,4,7 west 1
lamp 7,4,7 up 2
lamp 3,2,8 up 1
lamp 6,2,8 up 3
sconce 10,2,8 east 3
lamp 5,3,8 up 4
puddle 8,2,1 down 1
puddle 11,2,4 down 6
puddle 11,2,5 down 1
puddle 5,1,8 down 4
puddle 2,2,9 down 3
puddle 6,2,11 down 6

characters
critter 2,2,9
explorer 2,2,5
robot 9,3,4
critter 7,3,6
explorer 12,2,6
robot 8,2,4
critter 11,2,7
explorer 8,4,4
)";

// El museo, de noche. Al coger el ídolo salta la alarma y bajan cuatro paredes: la de la entrada y las que dan a la escalera principal. Entonces solo
// se sale por el tejado y el taller, y la puerta de carga se abre con una palanca desde dentro. Se puede dejar abierta antes de cogerlo.
const char* const kCityMuseumDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# levers: the keys that are levers: pulling one opens its door from afar.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# R the idol: the exit opens when someone takes it, and then the clock runs down.
# escape: the seconds to get out with it; without this line, the game works them out.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# w a security camera on the ceiling: it calls every guard if it sees you.
# raised: 1 is a step, a floor that you walk up onto, and 2 a platform, twice as high: you jump onto it, or go up from a step.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# music 1: another one in some cells of floor 1: s silence, h heavy, t thrash, d doom, c calm; . the one of the level.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
name: The city museum
tip: The golden idol is upstairs. When you take it, the museum locks itself up: find another way out before you touch it.
seed: h72
gravity: yes
music: calm
clever: yes
levers: b
escape: 80
guard 1: route 7,2,6 10,2,5 12,2,7 9,2,9 7,2,8 8,2,3 10,2,3 8,2,4
hunter 2: route 10,3,3 10,3,7 5,3,7 5,3,3
shooter 3: route 13,2,4 13,2,12 11,2,11 13,2,1

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |  ^|   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |*                       T          |   |   |   |
+---+---+   +---+---+---+---+   +---+---+   +   +---+---+
|   |   |   |   |   |   |   |   |   |   |       |   |   |
+---+---+   +---+---+---+---+   +---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+   +---+---+   +---+---+---+
|   |   |                       |   |   |   |   |   |   |
+---+---+   +---+---+-D-+---+   +---+---+   +---+---+---+
|   |   |   |   |           |   |   |   |   |   |   |   |
+---+---+   +---+   +   +   +   +---+---+   +---+---+---+
|   |   |                       |   |   |   |   |   |   |
+---+---+   +---+   +   +   +   +---+---+   +---+---+---+
|   |   |   |   |    !      |               |   |   |   |
+---+---+   +---+---+---+---+---+---+---+---+---+---+---+
|   |   |  ^|   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |                                               |   |
+---+   +---+-=-+---+---+---+-=-+---+---+---+---+   +---+
|       |  ^    |    b  |               D       |       |
+   +   +   +   +---+   +   +   +---+   +   +   +   +   +
|       B       |   |   |       |   |   =   |a  =   |   |
+   +   +   +   +   +   +   +   +---+   +---+---+   +   +
|   |   =               =                       | 3     |
+   +   +---+---+---+---+---+   +---+   +---+---+   +   +
|       |           |           |           |   |    *  |
+   +   +---+   +   +   +   +   +   +---+   +   +   +---+
|   |   |           D     1     D   |   |       =   |   |
+   +   +   +---+   +   +   +   +   +---+   +   +   +---+
|       |   |   |   |           |               |       |
+---+   +   +---+---+---+   +---+---+   +---+   +   +   +
|   |   =           |          ^|       |   |   |   |   |
+---+   +   +---+   +   +   +   +   +   +---+   +   +   +
|       |   |   |   D           D               =       |
+   +   +   +---+   +---+   +---+   +---+   +   +---+   +
|       |           |           |            P  |       |
+   +---+---+---+---+-=-+   +-=-+---+---+---+---+   +   +
|                                                       |
+   +   +---+   +---+   +   +   +   +---+   +---+   +   +
|       |   |                               |   |       |
+---+   +---+   +---+---+   +   +---+---+   +---+   +---+
|   |           |   |E       S      |   |           |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+-=-+---+---+---+-=-+---+---+---+---+---+---+
|   |   |  ^ V  |   |   |           |   |   |  ^|   |   |
+---+---+---+---+---+---+---+   +---+---+   +   +---+---+
|   |   |K  |   |w                    2 D   |   |   |   |
+---+---+   +   +   +---+-=-+---+-=-+   +   +   +---+---+
|   |   =           |               |   |       =   |   |
+---+---+   +   +   +   +   +   +   +   +---+---+---+---+
|   |   |       |   A        R      =   |   |   |   |   |
+---+---+---+---+   +   +   +   +   +   +   +   +---+---+
|   |   |       |   |               |           =   |   |
+---+---+   +   +   +-=-+---+-=-+---+   +   +   +---+---+
|   |   =                            w  |       |   |   |
+---+---+---+   +---+---+   +---+---+---+   +---+---+---+
|   |   |           |           |               =   |   |
+---+---+   +---+   +---+   +   +   +---+   +   +---+---+
|   |   |   |   |           |       |   |   |   |   |   |
+---+---+   +---+   +   +   +   +   +---+   +   +---+---+
|   |   |           |           |           |*  |   |   |
+---+---+---+-=-+---+---+-=-+---+---+---+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |                       |   |           |   |   |
+---+---+   +   +   +   +   +   +---+   +   +   +---+---+
|   |   |                *      |   |           |   |   |
+---+---+   +---+   +---+---+---+---+   +   +   +---+---+
|   |   |   |   |   |   |   |   |   |           |   |   |
+---+---+   +---+   +---+---+---+---+   +---+   +---+---+
|   |   |           |   |   |   |   |   |   |   |   |   |
+---+---+---+   +   +---+---+---+---+   +---+   +---+---+
|   |   |   |       |   |   |   |   |           |   |   |
+---+---+---+   +   +---+---+---+---+   +   +   +---+---+
|   |   |                                       |   |   |
+---+---+   +   +---+   +---+   +   +---+   +   +---+---+
|   |   |       |   |   |   |       |   |       |   |   |
+---+---+   +   +---+   +---+---+   +---+   +   +---+---+
|   |   |                   |   |               |   |   |
+---+---+   +   +   +   +   +---+   +   +   +   +---+---+
|   |   |                                       |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS
SSSSSSSSSSSSSS

walls 2
FFFFFFFFFFFFFF
FFBBBBWWWWWWFF
FFBBBBWWWWWWFF
FFBBBBWWWWWWFF
FFSSSSSSCCCCFF
FFSSSSSSCCCCFF
FFSSSSSSCCCCFF
FFSSSSSSCCCCFF
FFSSSSSSCCCCFF
FFSSSSSSCCCCFF
FFFFFFFFFFFFFF
FFFFFFFFFFFFFF
FFFFFFFFFFFFFF

walls 3
AAAAAAAAAAAAAA
AAWWWWWWWWWWAA
AAWWWWWWWWWWAA
AAWWWTTTTWWWAA
AAWWWTTTTWWWAA
AAWWWTTTTWWWAA
AAWWWWWWWWWWAA
AAWWWWWWWWWWAA
AAWWWWWWWWWWAA
AAWWWWWWWWWWAA
AAAAAAAAAAAAAA
AAAAAAAAAAAAAA
AAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAA
AAAAAAAABAAAAA
AAAAAAAABAAAAA
AAAAAMMMMAAAAA
AAAAAMMMMABAAA
AABAAMMMMAAAAA
AAAAAAAAAAAAAA
AAAABAAAAAAAAA
AAAAAAABAAAAAA
AAAAAAAAAAAAAA
AAAAAAAAAAAAAA
AAAAAAAAAAAAAA
AAAAAAAAAAAAAA

lights 1
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx
xxxxxxxxxxxxxx

lights 2
xxxxxxxxxxxxxx
xx----xx----xx
xx----xx----xx
xx----xx----xx
xxxxxxxx----xx
xxxxxxxx----xx
xxxxxxxx----xx
xxxxx...----xx
xxxxx...----xx
xxxxx...----xx
--------------
--------------
--------------

lights 3
..............
..........--..
..xx......--..
..xx......--..
..xx......--..
..........--..
..........--..
..------xxxx..
..------xxxx..
..------xxxx..
..............
..............
..............

lights 4
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

raised 1
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

raised 2
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

raised 3
..............
..............
..............
..............
.......2......
..............
..............
..............
..............
..............
..............
..............
..............

raised 4
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

music 1
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

music 2
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

music 3
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............
..............

music 4
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh
hhhhhhhhhhhhhh

signs
board 5,2,11 north City museum. Open from ten to six
plaque 5,2,2 north Restoration workshop. The staff come in through the roof
plaque 7,2,3 west Restoration workshop. The staff come in through the roof
board 2,2,2 east Loading bay. It only opens from the inside
plaque 5,3,4 east The golden idol. Please do not touch
plaque 10,3,4 east Staff only

triggers
take 8,3,5 close 7,2,10 south
take 8,3,5 close 7,3,7 south
take 8,3,5 close 4,3,7 south
take 8,3,5 close 11,3,7 south
take 8,3,5 appear 13,2,4
take 8,3,5 sound 8,3,5 bell
take 8,3,5 say The alarm! The museum is locking itself up
step 3,3,2 say The workshop. There must be a way to open that gate from here

objects
statue 6,2,5 west 1
statue 8,2,7 east 2
statue 6,2,7 west 3
statue 6,2,8 west 2
armor 9,2,5 north 1
armor 12,2,8 east 4
armor 10,2,10 south 3
banner 12,2,7 east 2
banner 9,2,8 west 3
banner 11,2,10 south 1
banner 9,2,10 west 4
vase 5,2,5 north 4
statue 3,2,6 north 1
vase 5,2,10 south 1
tombstone 4,2,6 down 2
tombstone 4,2,8 down 5
picture 7,3,3 north 3
picture 6,3,3 north 12
picture 10,3,4 west 7
picture 5,3,6 east 16
picture 6,3,7 south 21
picture 9,3,7 south 9
picture 10,3,4 east 14
picture 5,3,6 west 5
picture 6,3,3 south 24
statue 5,3,7 south 2
statue 10,3,7 south 3
statue 9,3,8 west 1
statue 12,3,9 west 2
statue 9,3,10 south 3
statue 3,3,9 west 1
statue 3,3,10 south 3
statue 12,3,5 east 1
statue 9,3,4 east 1
statue 6,3,4 north 2
vase 9,3,6 south 3
vase 6,3,6 west 6
mirror 8,3,10 east 2
crate 6,2,4 south 2
crate 4,2,4 south 3
shelf 5,2,4 south 2
barrel 4,2,2 east 1
lamp 7,3,4 up 1
lamp 8,3,5 up 1
bush 2,2,1 north 1
tree 3,2,1 south 4
bush 8,2,1 north 2
tree 11,2,1 south 1
tree 12,2,1 north 4
bush 13,2,1 east 6
tree 1,2,2 north 5
picture 3,2,2 north 8
barrel 5,2,2 west 1
mirror 12,2,2 north 6
tree 13,2,2 west 3
picture 9,3,2 east 16
picture 11,3,2 north 8
picture 12,3,2 north 2
crate 4,4,2 north 2
barrel 3,1,3 north 2
bush 1,2,3 west 5
barrel 4,2,3 east 3
barrel 5,2,3 east 3
picture 8,2,3 east 14
picture 11,2,3 south 4
tree 14,2,3 east 1
picture 3,3,3 north 5
statue 8,3,3 south 1
picture 10,3,3 north 16
picture 11,3,3 east 3
mirror 12,3,3 west 1
crate 12,4,3 east 6
vine 8,1,4 west 1
vine 11,1,4 west 4
tree 1,2,4 east 1
picture 9,2,4 south 9
picture 11,2,4 south 15
picture 12,2,4 east 10
plant 8,3,4 north 4
crate 5,4,4 east 6
crate 11,4,4 south 6
vase 11,1,5 west 4
tree 1,2,5 west 2
bush 2,2,5 east 1
vase 5,2,5 east 1
banner 12,2,5 north 6
statue 11,3,5 east 1
barrel 4,1,6 south 1
vase 5,1,6 south 6
vase 6,1,6 north 6
vine 8,1,6 east 2
tree 1,2,6 west 7
statue 4,2,6 south 3
picture 10,3,6 west 7
crate 12,4,6 east 3
vine 3,1,7 west 6
vase 8,1,7 east 3
tree 2,2,7 east 6
bush 13,2,7 west 6
picture 7,3,7 north 14
picture 11,3,7 west 13
picture 12,3,7 east 18
crate 5,4,7 south 3
crate 8,4,7 north 6
barrel 4,1,8 north 5
vase 5,2,8 east 6
armor 10,2,8 east 3
picture 3,3,8 west 5
picture 4,3,8 south 14
statue 6,3,8 north 1
picture 12,3,8 north 14
crate 4,4,8 east 6
barrel 3,1,9 west 6
vase 5,1,9 west 5
barrel 6,1,9 south 3
tree 2,2,9 east 4
vase 3,2,9 west 5
armor 10,2,9 south 5
armor 11,2,9 north 4
picture 6,3,9 north 22
picture 8,3,9 west 5
picture 9,3,9 east 15
mirror 11,3,9 east 4
crate 9,4,9 west 1
statue 4,2,10 north 3
picture 8,3,10 south 24
picture 10,3,10 north 21
crate 5,4,10 south 4
bush 1,2,11 west 6
tree 2,2,11 north 3
bush 11,2,11 north 2
bush 12,2,11 south 2
tree 14,2,11 east 1
bush 4,2,12 west 5
tree 6,2,12 south 3
tree 9,2,12 south 2
tree 14,2,12 south 7
bush 3,2,13 north 6
tree 11,2,13 west 7
drain 12,1,2 down 4
outlet 3,2,2 west 2
lamp 6,2,2 up 4
sconce 7,2,2 north 6
sconce 9,2,2 north 4
lamp 12,2,2 up 4
lamp 5,1,3 up 5
sconce 6,1,3 south 5
lamp 8,1,3 up 6
sconce 10,1,3 south 4
outlet 11,1,3 east 2
outlet 12,1,3 west 3
lamp 11,2,3 up 6
sconce 4,3,3 north 4
lamp 9,3,3 up 3
sconce 12,1,4 south 4
lamp 8,2,4 up 6
lamp 6,3,4 up 2
lamp 8,3,4 up 5
drain 9,2,5 down 6
lamp 3,3,5 up 5
sconce 5,3,5 west 7
lamp 9,3,5 up 2
sconce 10,3,5 east 1
lamp 11,3,5 up 6
lamp 5,1,6 up 4
sconce 7,1,6 south 6
drain 5,2,6 down 1
drain 6,2,6 down 6
sconce 4,3,6 east 6
drain 9,3,6 down 3
lamp 3,1,7 up 4
lamp 5,2,7 up 5
drain 10,2,7 down 6
sconce 11,2,7 south 5
sconce 3,3,7 south 1
lamp 6,3,7 up 2
lamp 8,3,7 up 1
lamp 9,3,7 up 3
lamp 8,1,8 up 5
drain 5,2,8 down 3
drain 3,1,9 down 1
lamp 5,1,9 up 4
lamp 6,1,9 up 5
drain 7,1,9 down 2
lamp 8,2,9 up 3
drain 9,2,9 down 3
lamp 11,2,9 up 4
lamp 6,3,9 up 6
sconce 4,2,10 south 4
lamp 9,2,10 up 5
lamp 10,2,10 up 4
sconce 5,3,10 east 4
sconce 11,3,10 east 6
puddle 3,2,2 down 2
puddle 11,1,3 down 3
puddle 12,1,3 down 2
puddle 2,2,4 down 6
puddle 6,2,5 down 3
puddle 7,1,6 down 6
puddle 8,1,6 down 4
puddle 7,2,6 down 1
puddle 5,2,7 down 4
puddle 8,2,8 down 6
puddle 11,1,9 down 2
puddle 6,2,11 down 4
puddle 14,2,11 down 5
puddle 10,2,12 down 5

characters
critter 6,3,6
explorer 10,2,5
robot 8,2,4
critter 3,3,10
explorer 12,4,10
robot 12,3,7
critter 12,3,3
explorer 11,2,10
robot 4,4,8
critter 5,3,7
explorer 4,2,1
robot 12,2,8
)";

// El transatlántico. El agua empieza a subir al salir del camarote del polizón, una planta cada 20 segundos, hasta la primera clase. Las compuertas se
// cierran al acercarse y hay que dar un rodeo. A quien se ahoga le espera el barco vacío, y todo vuelve a empezar.
const char* const kLinerDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# ground: . cool, ~ red hot: standing on it burns.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle or snow: what the fields and the landscape are like. Without it, meadow.
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
# 'flood': the water rises from the lowest floor it can reach up to the one of that cell, and how many seconds each floor takes.
name: The ocean liner
tip: The sea is coming into the hold. Climb, deck by deck: the bridge is at the very top, and its key is in one of the first class cabins.
seed: 3
gravity: yes
land: coast
music: thrash
clever: yes
guard 1: route 14,1,6 10,1,7 10,1,4 14,1,7
guard 2: route 12,3,5 5,3,5 14,3,5
shooter 3: route 4,4,4 14,4,7 6,4,5 14,4,3
shooter 4: still only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|                                  ^                                |
+   +   +   +   +---+   +   +   +   +   +   +---+   +   +   +   +   +
|  ^    |                   |                                       |
+   +   +   +---+---+---+-=-+---+---+---+---+---+---+---+   +   +   +
|           |   |   |               D           |      ^|           |
+   +   +   +---+   +---+   +---+   +   +---+---+   +   +   +---+   +
|           |   |   |   |   |   |   |   |   |   |       |          ^|
+   +   +   +---+   +---+   +---+   +   +---+---+   +---+   +   +   +
|           |S  D                                       |           |
+   +   +   +---+   +---+   +---+   +   +---+   +---+   +   +   +   +
|   |       |   |   |   |   |   |   |   |   |   |   | 1 |           |
+   +   +   +---+   +---+---+---+   +   +---+   +---+   +   +   +   +
|           |   |                *  D                   |           |
+   +---+   +---+-=-+---+---+---+---+-=-+---+---+---+---+   +---+---+
|    *                                  |                   |   |   |
+   +   +   +   +---+   +   +   +   +   +   +   +   +   +   +---+---+
|                              ^                            |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|                                                                   |
+   +   +   +   +   +   +   +   +   +   +   +   +   +   +   +   +   +
|                                                                   |
+   +   +   +---+---+-=-+---+---+-=-+---+-=-+---+-=-+---+   +   +   +
|           |        *      DK          |    V  |   |   |           |
+   +   +   +---+---+   +   +   +---+   +   +   +   +   +   +   +   +
|           |               |   |   |   |       |   |   |           |
+   +   +   +   +   +---+   +   +---+   +---+-D-+   +   +   +   +   +
|      ^    |                                           |           |
+   +   +   +   +   +---+---+   +---+   +-D-+---+   +   +   +   +   +
|           |  ^|           |   |   |   |       |   |   |           |
+   +   +   +   +   +   +   +   +---+   +   +   +   +   +   +   +   +
|           |   |           D           D    P  |   |   |           |
+   +   +   +---+---+-=-+---+-=-+---+-=-+---+-=-+---+-=-+   +---+---+
|                                                           |   |   |
+   +   +   +   +   +   +   +   +   +   +   +   +   +   +   +---+---+
|                                                           |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+-=-+-=-+---+-=-+---+-=-+---+-=-+---+-=-+-=-+---+---+---+---+
|   |   |           |       |!  D    a      |       |   |   |   |   |
+---+---+   +   +   +   +   +   +   +---+   +   +   +   +---+---+---+
|   |   |           |           |           |       |  ^|   |   |   |
+---+---+---+-D-+---+---+-D-+---+-D-+---+---+---+-D-+   +   +---+---+
|   |  ^|                                     2             |   |   |
+---+---+---+   +---+-D-+---+---+---+---+-D-+---+-D-+---+   +---+---+
|   |   |   |   |               |           |           |   |   |   |
+---+---+   +   +   +   +   +   +   +   +   +   +   +   +---+---+---+
|   |   |H      |               D           |*          |   |   |   |
+---+---+-=-+---+-=-+---+-=-+---+-=-+---+-=-+---+-=-+-=-+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |                                               |   |   |   |
+---+---+   +   +---+   +---+-=-+---+-=-+---+   +   +   +---+---+---+
|   |   |     3 |   |   |                  ^|               |   |   |
+---+---+   +   +---+   +   +   +---+---+   +   +---+   +   +---+---+
|   |                   A                   =   |   |        !  |   |
+---+---+   +---+   +   +   +---+   +   +   +   +---+   +   +---+---+
|   |   |   |   |       |           |       |               |   |   |
+---+---+   +---+   +   +---+-=-+---+-=-+---+   +   +   +---+---+---+
|   |   |                                               |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+-=-+-=-+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |           |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   =E          =   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +   +   +---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |     4     =   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+-=-+-=-+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF
FFFWWWWWWMMMMMFFF
FFFWWWWWWMMMMMFFF
FFFWWWWWWMMMMMFFF
FFFWWWWWWMMMMMFFF
FFFWWWWWWMMMMMFFF
FFFFFFFFFFFFFFFSS
FFFFFFFFFFFFFFFSS

walls 2
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF
FFFMTTTTTTWWWWFFF
FFFMTTTTTTWWWWFFF
FFFMTTTTTTWWWWFFF
FFFMTTTTTTWWWWFFF
FFFMTTTTTTWWWWFFF
FFFFFFFFFFFFFFFSS
FFFFFFFFFFFFFFFSS

walls 3
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAWWWWWWWWWWWWAAA
AAWWWWWWWWWWWWWAA
AAWWWWWWWWWWWWWAA
AAWWWWWWWWWWWWWAA
AAWWWWWWWWWWWWAAA
AAAAAAAAAAAAAAAFF
AAAAAAAAAAAAAAAFF

walls 4
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAMAWWWWWAAAAAA
AAAAAAWWWWWAMAAAA
AAAMAAWWWWWAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAWWWAAAAAA
AAAAAAMAWWWAAAAAA
AAAAAAAAWWWAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

lights 1
.................
.................
...~~~~~~~~~~~...
...~~~~~~~~~~~...
....~~~~~~~~~~...
...~~~~~~~~~~~...
...~~~~~~~~~~~...
.................
.................

lights 2
.................
.................
...~~~~~~~~~~~...
...~~~~~~~~~~~...
...~~~~~~~~~~~...
...~~~~~~~~~~~...
...~~~~~~~~~~~...
.................
.................

lights 3
.................
.................
..-------------..
..-------------..
..-------------..
..-------------..
..-------------..
.................
.................

lights 4
.................
.................
.................
.................
.................
.................
.................
.................
.................

lights 5
.................
.................
.................
.................
.................
.................
.................
.................
.................

ground 1
.................
.................
.................
.................
.................
.................
.................
.................
.................

ground 2
.................
.................
.................
.................
.................
.....~...........
.....~...........
.................
.................

ground 3
.................
.................
.................
.................
.................
.................
.................
.................
.................

ground 4
.................
.................
.................
.................
.................
.................
.................
.................
.................

ground 5
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 1
~~~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~~~~~~~~~~~~~..
~~~~~~~~~~~~~~~..

water 2
~~~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~...........~~~
~~~~~~~~~~~~~~~..
~~~~~~~~~~~~~~~..

water 3
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 4
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 5
.................
.................
.................
.................
.................
.................
.................
.................
.................

sounds
machine 12,1,5 10
bell 15,4,5 20 sometimes
waves 3,4,5 14
waves 14,4,6 14

signs
note 5,1,6 west Stowaway: if the ship sinks, nobody will come for you. The stairs are at the bow
plaque 14,2,4 east Third class. The stairs to first class are at the stern
plaque 5,3,5 south First class. The deck is at the bow
plaque 6,4,4 east Bridge. The captain keeps the key in the cabin

triggers
step 5,1,5 flood 8,3,5 20
step 5,1,5 sound 14,1,4 thunder
step 5,1,5 say The ship has hit the rocks. The sea is coming in!
step 7,1,5 close 9,1,5 east
step 10,2,5 close 7,2,5 east
step 10,2,5 say The watertight doors are closing. Go around!
step 7,3,5 close 8,3,5 east

objects
mast 15,4,4 down 1
prow 15,3,5 east 1
crate 6,1,3 north 1
shelf 9,1,3 north 6
barrel 11,1,3 north 1
crate 12,1,3 east 4
barrel 14,1,3 north 1
crate 4,2,3 west 6
plant 5,2,3 south 4
plant 8,2,3 north 6
crate 12,2,3 east 1
shelf 11,3,3 east 2
mirror 14,3,3 north 5
crate 4,4,3 north 1
barrel 5,4,3 south 5
barrel 6,4,3 north 2
barrel 7,4,3 south 1
crate 12,4,3 north 6
mirror 5,2,4 north 3
plant 6,2,4 south 2
vase 8,2,4 west 6
picture 12,2,4 east 2
shelf 14,2,4 west 6
shelf 3,3,4 west 5
picture 5,3,4 south 4
shelf 9,3,4 west 3
crate 12,3,4 west 4
shelf 13,3,4 east 4
mirror 14,3,4 west 1
shelf 15,3,4 north 6
shelf 9,4,4 south 3
barrel 13,4,4 south 2
barrel 11,1,5 north 4
crate 12,1,5 north 6
crate 13,1,5 south 2
crate 4,2,5 west 6
vase 6,2,5 north 2
shelf 11,2,5 north 6
mirror 12,2,5 south 5
crate 3,3,5 north 5
shelf 6,3,5 north 6
shelf 7,3,5 south 6
shelf 8,3,5 north 5
picture 10,3,5 north 3
shelf 11,3,5 north 3
shelf 12,3,5 south 3
shelf 14,3,5 south 5
barrel 4,4,5 south 6
shelf 8,4,5 south 5
shelf 9,4,5 north 6
crate 10,4,5 north 4
crate 16,4,5 south 6
crate 10,1,6 west 5
vase 8,2,6 west 3
shelf 11,2,6 west 4
shelf 12,2,6 north 1
picture 13,2,6 east 9
shelf 3,3,6 north 3
picture 5,3,6 west 15
shelf 10,3,6 north 3
shelf 11,3,6 east 3
shelf 12,3,6 north 2
barrel 5,4,6 west 4
barrel 6,4,6 east 2
barrel 12,4,6 west 4
crate 13,4,6 north 5
barrel 12,1,7 south 4
barrel 13,1,7 south 1
barrel 14,1,7 south 1
picture 9,2,7 south 12
crate 13,2,7 south 2
crate 14,2,7 west 2
mirror 4,3,7 east 1
picture 8,3,7 south 14
barrel 5,4,7 south 6
sconce 5,1,3 north 3
lamp 6,1,3 up 3
sconce 12,1,3 south 3
sconce 13,1,3 west 1
drain 5,2,3 down 1
outlet 7,2,3 north 2
outlet 10,2,3 east 6
lamp 13,2,3 up 2
lamp 14,2,3 up 2
lamp 3,3,3 up 6
sconce 14,3,3 west 6
sconce 7,1,4 west 1
sconce 10,1,4 east 1
sconce 13,1,4 west 2
drain 4,2,4 down 6
drain 6,2,4 down 6
lamp 9,3,4 up 6
sconce 10,3,4 south 5
sconce 7,4,4 west 2
lamp 10,4,4 up 1
lamp 7,1,5 up 2
lamp 9,1,5 up 3
sconce 14,1,5 east 1
lamp 7,2,5 up 3
lamp 10,2,5 up 3
lamp 13,2,5 up 3
sconce 14,2,5 east 2
lamp 3,3,5 up 6
lamp 7,3,5 up 4
lamp 12,3,5 up 4
lamp 7,4,5 up 1
drain 10,1,6 down 1
sconce 12,1,6 east 2
outlet 4,2,6 west 3
sconce 5,2,6 west 1
sconce 13,2,6 west 5
sconce 14,2,6 west 2
lamp 9,3,6 up 6
lamp 12,3,6 up 5
sconce 14,3,6 north 5
sconce 5,1,7 west 1
lamp 6,1,7 up 2
outlet 13,1,7 north 6
sconce 5,2,7 south 3
sconce 9,2,7 north 2
lamp 6,3,7 up 5
puddle 7,2,3 down 4
puddle 10,2,3 down 3
puddle 4,4,5 down 6
puddle 4,2,6 down 3
puddle 8,4,7 down 5

characters
critter 9,2,5
explorer 7,4,4
robot 10,2,4
critter 4,2,7
explorer 6,3,7
robot 9,4,5
critter 14,4,3
explorer 13,1,7
robot 6,3,6
critter 5,4,5
explorer 6,1,3
robot 8,2,6
)";

// El teatro. La palanca de la cabina apaga la sala y abre el foso, donde está la llave. Con ella se levanta el telón: los focos se encienden en cada
// trozo del escenario al pisarlo, y se apagan en el de antes. Los decorados tapan de los tiros que llegan de las butacas. Desde
// el gallinero y desde la pasarela se ve todo el escenario.
const char* const kTheaterDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# _ a low wall: you see and shoot over it, and whoever crouches behind it is covered.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# wraith 1: like guard 1, but it can only be seen in the mirrors and the puddles.
# levers: the keys that are levers: pulling one opens its door from afar.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# i an innocent person, in hiding: a guard who finds them kills them.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# ceiling: h is the upper part of a tall room: just air where there is no way in, and a balcony where there is.
# raised: 1 is a step, a floor that you walk up onto, and 2 a platform, twice as high: you jump onto it, or go up from a step.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# music 1: another one in some cells of floor 1: s silence, h heavy, t thrash, d doom, c calm; . the one of the level.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The theater
tip: To get to the stage door you have to cross the stage. The key is under it. And they say that only the mirrors see who lives down there.
seed: h75
gravity: yes
music: calm
clever: yes
levers: a
guard 1: route 12,2,8 13,2,9 8,2,9 8,2,7 12,2,7
shooter 2: route 9,2,6 5,2,6 12,2,6
wraith 3: random

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |            T  |   |   |   |   |   |   |    c      |   |   |
+---+   +---+---+---+---+---+---+---+---+---+   +   +   +---+---+
|   |   |   |   |   |        i  |           |   |       |   |   |
+---+   +---+---+---+   +   +---+   +   +---+   +---+   +---+---+
|   |  ^|   |   |   |       |   | 3         |   |   |   |   |   |
+---+   +---+---+---+   +   +---+   +---+   +   +---+   +---+---+
|   |   |   |   |   |               |   |   D           |   |   |
+---+   +---+---+---+   +---+   +   +---+   +---+---+-&-+---+---+
|   |               A   |   |               |   |   |   |   |   |
+---+   +---+---+---+   +---+   +---+   +   +---+---+   +---+---+
|   |   |   |   |   |                       |   |   |   |   |   |
+---+   +---+---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |                   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+---+   +---+---+
|   |   |   |   |   |                                   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |            *  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |                           ?   |   |            !  |   |   |
+---+   +---+   +---+---+   +---+   +---+   +---+---+---+---+---+
|   |   |   |    !  |   |    H  |    *                  |   |E  |
+   +   +---+---+---+---+---+---+---+---+---+---+---+   +---+   +
|   |       |       |               |               |       |   |
+   +   +---+   +   +   +   +   +   +   +   +   +   +   +   +   +
|   |       &       |       |       |       |       &       C   |
+   +---+   +   +   +   +   +   +   +   +   +   +   +   +   +   +
|   |       |               |               |       |   |   |   |
+   +   +   +---+-_-+-_-+-_-+-_-+-_-+-_-+-_-+-_-+---+   +   +   +
|   |   |   |                     2                 |       |   |
+   +   +---+   +-_-+-_-+-_-+   +-_-+-_-+-_-+-_-+---+   +---+   +
|   |       |           |                           |   |   |   |
+   +   +   +---+-_-+-_-+-_-+   +-_-+-_-+-_-+-_-+   +   +   +   +
|   =       D                           |     1     |  ^    =   |
+   +   +   +   +-_-+-_-+-_-+   +-_-+-_-+-_-+-_-+   +   +   +---+
|   |       |                    i  |               |       |   |
+   +---+---+---+---+-D-+---+---+---+---+-D-+---+---+---+---+---+
|   |   |       D       |   |       |   |       D    P  =   |   |
+   +---+---+   +   +---+---+   +   +---+---+   +   +   +---+---+
|   |   =K      |  ^                           ^|   |*  |   |   |
+   +---+-=-+---+-=-+-=-+---+-D-+---+-=-+-=-+---+---+-=-+---+---+
|                                                               |
+---+   +   +---+---+   +   +   +   +   +---+   +---+   +   +---+
|   |       |   |            S                  |   |       |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+-=-+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |*      |    V  |   |   |   |   |   |   |   |   |   |   |   |
+---+   +   +   +   +---+---+---+---+---+---+---+---+---+---+---+
|   =       |       |   |   |   |   |   |   |   |   |   |   |   |
+---+   +   +---+   +---+---+---+---+---+---+---+---+---+---+---+
|   |               |   |   |   |   |   |   |   |   |   |   |   |
+---+---+-D-+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |                                               |   |   |
+---+---+   +---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |       |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+---+---+---+   +---+---+
|   |   |   |                   |                   |   |   |   |
+---+---+---+   +---+---+---+---+---+---+---+---+   +   +---+---+
|   |   |   |                                   |   |   |   |   |
+---+---+---+   +---+---+-=-+-=-+-=-+---+---+---+   +   +---+---+
|   |   |   |   |   |   |           |a  |   |   |   |   |   |   |
+---+---+---+   +---+---+   +   +   +   +---+---+   +---+---+---+
|   |   |   |   |   |   |               |   |   |   |   |   |   |
+---+---+---+   +---+---+---+-D-+---+---+---+---+   +---+---+---+
|   |   |   |                                       |   |   |   |
+---+---+---+---+   +---+   +---+---+   +---+   +---+---+---+---+
|   |   |   |   |           |   |   |           |   |   |   |   |
+---+---+---+---+---+-=-+-=-+---+---+-=-+-=-+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
BBBBBBBBBBBBBBBB
BBBBBBBBBBBCCCBB
BBBBBMMMMMMCCCBB
BBBBBMMMMMMCCCBB
BBBBBMMMMMMCCCBB
BBBBBMMMMMMBBBBB
BBBBBMMMMMMBBBBB
BBBBBBBBBBBBBBBB
BBBBBBBBBBBBBBBB
BBBBBBBBBBBBBBBB
BBBBBBBBBBBBBBBB
BBBBBBBBBBBBBBBB
BBBBBBBBBBBBBBBB

walls 2
SBBBBBBBBBBBBBBS
FBBBBBBBBBBBBBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBF
FBBWWWWWWWWWWBBS
FFBBBBWBBWBBBBFS
FFBBBBBBBBBBBBFS
FFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFF

walls 3
AWWWWBBBBBBBBBBA
AWWWWBBBBBBBBBBA
AWWWWBBBBBBBBMMA
AMMMMMMMMMMMMMMA
AMMMMMMMMMMMMMMA
ABBWWWWWWWWWWMMA
ABBWWWWWWWWWWMMA
ABBWWWMMMMWWWMMA
ABBWWWMMMMWWWMMA
ABBBBBBBBBBBBBBA
ABBBBBBWWBBBBBBA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAABBBBBBBBAAAA
AAAABBBBBBBBAAAA
AAAABBBBBBBBAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAA

lights 1
xxxxxxxxxxxxxxxx
xxxxxxxxxxx---xx
xxxxxxxxxxx---xx
xxxxxxxxxxx---xx
xxxxxxxxxxx---xx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx

lights 2
x--xxxxxxxxxxxxx
x--xxxxxxxxxxxxx
x--xx--xx--xx--x
x--xx--xx--xx--x
x--xx--xx--xx--x
xxx..........--x
xxx..........--x
xxx..........--x
xxx..........--x
x..............x
x..............x
xxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxx

lights 3
.----...........
.----...........
.----...........
.---xxxxxxxxx--.
.--------------.
.--------------.
.--------------.
...-........-...
...-........-...
...-........-...
................
................
................

lights 4
................
................
................
................
................
................
................
................
................
................
................
................
................

ceiling 1
................
................
................
.....v..........
........v.......
................
..........v.....
................
................
................
................
................
................

ceiling 2
................
................
................
................
................
................
................
................
................
................
................
................
................

ceiling 3
................
................
.....hhhhhhhh...
...hhhnnnhhhhh..
...hhhhhhhhhhh..
...hhhhhhhhhh...
...hhhhhhhhhh...
...hhh....hhh...
...hhh....hhh...
................
................
................
................

ceiling 4
................
................
................
................
................
................
................
................
................
................
................
................
................

raised 1
................
................
................
................
................
................
................
................
................
................
................
................
................

raised 2
................
................
...1222222221...
...1222222221...
...1222222221...
................
................
................
................
................
................
................
................

raised 3
................
................
................
................
................
................
................
................
................
................
................
................
................

raised 4
................
................
................
................
................
................
................
................
................
................
................
................
................

music 1
................
................
................
................
................
................
................
................
................
................
................
................
................

music 2
................
................
...tttttttttt...
...tttttttttt...
...tttttttttt...
................
................
................
................
................
................
................
................

music 3
................
................
................
................
................
................
................
................
................
................
................
................
................

music 4
................
................
................
................
................
................
................
................
................
................
................
................
................

signs
board 9,2,12 north Tonight, The Phantom. Last show
plaque 9,3,9 south House lights. Do not touch during the show
plaque 3,3,5 south The star's dressing room
note 4,1,6 north Nobody has seen him. But look in the mirrors
plaque 15,2,3 east Stage door

triggers
take 10,3,8 light 8,2,8 off
take 10,3,8 sound 8,2,8 bell
take 10,3,8 say The lights go down. The show is about to begin
take 13,1,2 open 3,2,4 east
take 13,1,2 open 13,2,4 east
take 13,1,2 open 14,1,5 south
take 13,1,2 appear 9,1,4
take 13,1,2 sound 8,2,4 thunder
take 13,1,2 say The curtain goes up. And there is somebody at the spotlights
step 4,2,4 light 4,2,4 on
step 6,2,5 light 6,2,5 on
step 6,2,5 light 4,2,4 off
step 8,2,3 light 8,2,3 on
step 8,2,3 light 6,2,5 off
step 10,2,5 light 10,2,5 on
step 10,2,5 light 8,2,3 off
step 12,2,3 light 12,2,3 on
step 12,2,3 light 10,2,5 off
step 14,2,4 light 12,2,3 off
step 14,2,4 sound 13,2,4 bell

objects
mirror 6,1,5 west 1
mirror 11,1,7 south 1
mirror 9,1,4 west 1
mirror 8,1,7 south 1
puddle 9,1,5 down 1
puddle 6,1,6 down 2
mirror 14,1,4 east 1
lamp 7,1,4 up 7
lamp 10,1,6 up 5
lamp 4,2,4 up 4
lamp 6,2,4 up 5
lamp 8,2,4 up 4
lamp 10,2,4 up 5
lamp 12,2,4 up 4
lamp 5,2,3 up 4
crate 2,2,7 west 3
banner 7,2,3 north 1
banner 11,2,3 north 1
banner 9,2,3 north 2
mirror 5,3,2 east 1
barrel 4,2,1 north 4
barrel 5,2,1 south 2
mirror 6,2,1 north 4
picture 7,2,1 north 1
crate 8,2,1 north 4
crate 14,2,1 south 2
crate 5,1,2 south 5
banner 13,1,2 north 6
picture 2,2,2 west 8
barrel 4,2,2 west 3
barrel 5,2,2 south 3
barrel 8,2,2 south 2
barrel 9,2,2 west 6
picture 4,3,2 south 6
barrel 10,1,3 north 4
crate 11,1,3 south 4
banner 13,1,3 west 2
crate 2,2,3 west 3
barrel 3,2,3 east 1
mirror 6,2,3 north 3
shelf 2,3,3 west 4
picture 4,3,3 north 7
crate 2,1,4 west 3
crate 10,1,4 south 5
crate 11,1,4 east 3
tree 1,2,4 west 1
mirror 5,2,4 east 1
crate 8,2,4 west 6
crate 9,2,4 east 2
crate 12,2,4 west 2
tree 16,2,4 east 1
crate 6,3,4 south 5
crate 10,3,4 north 1
crate 12,3,4 north 6
crate 8,1,5 north 5
crate 11,1,5 west 3
barrel 13,1,5 south 6
barrel 14,3,5 east 6
picture 2,1,6 west 9
barrel 5,1,6 north 6
crate 6,1,6 east 1
crate 8,1,6 west 6
crate 11,1,6 east 4
picture 14,1,6 east 16
barrel 3,2,6 west 3
mirror 4,2,6 west 1
mirror 13,2,6 east 3
picture 15,2,6 south 12
shelf 4,3,6 west 2
shelf 8,3,6 east 2
shelf 9,3,6 west 3
barrel 2,1,7 east 3
crate 7,1,7 south 2
barrel 10,1,7 south 5
tree 1,2,7 west 2
crate 3,2,7 east 4
shelf 6,2,7 east 4
shelf 7,2,7 west 2
picture 15,2,7 north 10
shelf 4,3,7 west 3
picture 5,3,7 north 21
mirror 12,3,7 east 5
shelf 13,3,7 west 2
picture 5,1,8 south 24
barrel 14,1,8 west 1
crate 4,2,8 north 6
crate 13,2,8 east 5
barrel 14,2,8 west 5
shelf 13,3,8 east 3
crate 6,1,9 west 1
crate 13,1,9 north 1
barrel 2,2,9 west 1
barrel 3,2,9 south 1
shelf 7,2,9 south 5
shelf 8,2,9 south 4
mirror 9,2,9 east 3
crate 10,2,9 west 1
shelf 13,2,9 east 4
crate 14,2,9 west 2
barrel 15,2,9 south 6
crate 7,3,9 west 6
crate 3,2,10 north 4
barrel 4,2,10 north 6
crate 11,2,10 west 5
picture 4,3,10 south 23
barrel 5,3,10 north 1
picture 7,3,10 north 20
mirror 10,3,10 north 6
barrel 11,1,11 south 4
barrel 12,1,11 south 6
crate 9,2,11 south 3
crate 10,2,11 north 2
barrel 12,2,11 south 1
crate 13,2,11 west 6
tree 2,2,12 north 2
bush 4,2,12 south 1
tree 5,2,12 south 3
bush 7,2,12 north 5
bush 12,2,12 north 5
bush 15,2,12 north 4
bush 16,2,12 east 1
tree 2,2,13 west 1
tree 3,2,13 south 1
bush 5,2,13 north 6
tree 6,2,13 south 4
tree 10,2,13 south 1
tree 12,2,13 south 1
tree 15,2,13 south 1
lamp 2,2,1 up 4
drain 8,2,1 down 6
sconce 9,2,1 east 4
lamp 12,2,1 up 4
sconce 4,3,1 west 4
lamp 5,3,1 up 4
drain 3,1,2 down 1
sconce 4,1,2 north 4
sconce 5,1,2 east 6
drain 13,1,2 down 6
sconce 14,1,2 north 4
sconce 4,2,2 south 4
lamp 7,2,2 up 6
drain 10,2,2 down 3
drain 14,2,2 down 5
lamp 2,3,2 up 5
drain 6,1,3 down 3
lamp 7,1,3 up 6
drain 10,1,3 down 5
lamp 13,1,3 up 5
lamp 14,2,3 up 6
sconce 5,3,3 south 6
drain 7,1,4 down 3
outlet 11,1,4 north 4
sconce 12,1,4 east 6
drain 3,3,4 down 5
lamp 5,3,4 up 6
lamp 11,3,4 up 6
drain 2,1,5 down 2
lamp 8,1,5 up 6
sconce 14,1,5 east 6
lamp 4,2,5 up 4
outlet 3,1,6 north 2
sconce 5,1,6 south 6
outlet 9,1,6 south 5
lamp 2,2,6 up 6
lamp 9,2,6 up 2
lamp 14,2,6 up 5
lamp 15,2,6 up 6
drain 2,1,7 down 1
sconce 6,1,7 south 4
sconce 7,1,7 north 6
sconce 4,2,7 south 1
lamp 8,2,7 up 6
lamp 9,2,7 up 3
lamp 11,2,7 up 3
lamp 12,2,7 up 1
lamp 13,2,7 up 3
sconce 13,3,7 east 4
sconce 14,3,7 west 5
sconce 2,1,8 south 5
drain 3,1,8 down 5
lamp 6,1,8 up 6
lamp 14,1,8 up 5
lamp 2,2,8 up 4
lamp 9,2,8 up 3
sconce 10,2,8 east 2
lamp 15,2,8 up 6
sconce 4,3,8 west 5
sconce 10,3,8 north 3
sconce 7,1,9 south 6
lamp 8,1,9 up 6
sconce 10,1,9 north 4
lamp 14,1,9 up 4
outlet 2,2,9 south 5
sconce 13,2,9 south 3
sconce 7,3,9 south 2
lamp 9,3,9 up 3
lamp 9,1,10 up 5
outlet 3,2,10 west 5
drain 6,2,10 down 4
outlet 4,3,10 west 1
lamp 6,3,10 up 3
lamp 7,3,10 up 3
lamp 10,3,10 up 7
lamp 11,3,10 up 4
sconce 12,3,10 north 1
outlet 10,1,11 south 5
lamp 4,2,11 up 3
lamp 6,2,11 up 9
lamp 7,2,11 up 3
lamp 9,2,11 up 3
drain 12,2,11 down 6
sconce 12,3,11 south 3
puddle 1,2,2 down 2
puddle 2,2,2 down 4
puddle 12,3,4 down 5
puddle 9,1,6 down 3
puddle 5,1,8 down 3
puddle 8,3,8 down 6
puddle 6,1,9 down 3
puddle 2,2,9 down 2
puddle 3,2,10 down 3
puddle 4,2,10 down 4
puddle 11,3,10 down 5
puddle 10,1,11 down 1
puddle 14,2,11 down 2
puddle 6,2,12 down 6
puddle 11,2,12 down 3
puddle 12,2,13 down 5
lamp 7,3,5 up 5
lamp 9,3,3 up 4
lamp 11,3,5 up 5
lamp 13,3,3 up 4
lamp 6,3,3 up 5
lamp 8,3,3 up 4
lamp 12,3,5 up 4
lamp 13,3,5 up 5
lamp 12,3,9 up 2

characters
critter 7,1,9
explorer 14,3,6
robot 5,3,6
critter 13,2,11
explorer 1,2,7
robot 7,3,10
critter 5,2,10
explorer 7,2,4
robot 5,3,3
critter 3,2,8
explorer 9,3,6
)";

// La mina inundada. Las palancas arrancan dos bombas: con la primera se vacía la segunda galería, y con la otra, hasta el fondo, donde está la
// llave. Al cogerla se paran, el agua vuelve a subir y se abre un atajo. La araña espera bajo el agua.
const char* const kFloodedMineDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# levers: the keys that are levers: pulling one opens its door from afar.
# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
# 'flood': the water rises from the lowest floor it can reach up to the one of that cell, and how many seconds each floor takes.
# 'drain': the water the level starts with goes down, from the highest floor to the one of that cell, and how many seconds each floor takes.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The flooded mine
tip: The key is at the very bottom, and the mine is full of water. The pumps still work: there is a lever for each one.
seed: h74
gravity: yes
music: doom
clever: yes
levers: a b
guard 1: route 12,4,6 12,4,8 4,4,8 4,4,5 10,4,5
spider 2: random
hunter 3: route 6,4,3 10,4,3 8,4,7

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |  ^|   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |        c      |   |   |   |   |   |   |
+---+---+---+---+---+   +---+   +   +---+---+   +---+---+---+
|   |   |           B               &           |   |   |   |
+---+---+   +---+---+   +   +---+   +---+---+   +---+---+---+
|   |   |   |   |   |               |   |   |   |   |   |   |
+---+---+   +---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+---+---+---+---+---+---+---+   +---+---+---+
|   |   |  ^            |   |   |   |*          |   |   |   |
+---+---+---+---+---+   +---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |!  |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   | 2         |   |   |  ^|   |   |   |           |   |
+---+---+   +---+   +---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +---+---+   +---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +---+---+   +---+---+---+---+---+   +---+
|   |   |                               |   |   |   |   |   |
+---+---+   +---+---+---+---+---+---+   +---+---+---+   +---+
|   |   |   |   |           |   |   |                  ^|   |
+---+---+   +---+   +---+   +   +---+   +---+---+---+---+---+
|   |   |   |   |H  |   |       |   |   |   |   |   |   |   |
+---+---+   +---+---+---+   +   +---+   +---+---+---+---+---+
|   |   |                               |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |b  |           |   |   |   |   |   |   |   |
+---+---+---+---+   +   +   +   +---+---+---+---+---+---+---+
|   |   |   |   |       |   |   |   |                   |   |
+---+---+---+---+   +   +   +---+---+   +---+---+---+   +---+
|   |           |           |   |   |   |   |   |   |   |   |
+---+   +---+   +---+-A-+---+---+---+   +---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |        *  |   |   |   |
+---+   +---+   +---+   +---+---+---+---+---+---+---+   +---+
|   |  ^|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+   +---+   +---+---+---+---+---+---+---+   +---+
|   |   |   |                                           |   |
+---+   +---+---+---+   +---+   +---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+   +---+---+---+   +---+   +---+---+---+   +---+---+---+
|   |                           |   |   |   |  ^|   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |V  |   |   |   |   |!  |    a  |
+---+---+---+---+---+---+---+-?-+---+---+---+---+   +---+   +
|   |  ^        |   |                   |   |   |       |   |
+---+   +---+   +---+   +---+---+---+   +---+---+   +   +   +
|   |   |   |*  |   | 3 |   |   |   |   |   |   |           |
+---+   +---+---+---+   +---+---+---+   +---+---+---+-D-+---+
|   |   |   |   |   |   |   |  h|   |   |   |   |   |   |   |
+---+   +---+---+---+   +---+   +---+   +---+---+---+   +---+
|   |                                                   |   |
+---+---+---+   +---+---+---+   +---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   | 1 |   |   |   |
+---+---+---+   +---+---+---+   +---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |           |
+---+---+---+   +---+---+---+   +---+---+---+   +   +---+   +
|   |   |   |                                               |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+   +
|   |   |   |   |   |   |   |   |   |   |   |   |        K  |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |       |   |
+---+---+   +---+---+---+---+---+---+---+---+---+   +   +---+
|   |       |   |   |   |   |   |   |   |   |   |        *  |
+---+   +   +---+---+---+---+---+---+---+---+---+   +   +   +
|           |   |       =           |                       |
+   +   +   +---+   +   +   +   +---+   +   +---+---+   +   +
|       |               |           |       |P      =       |
+---+   +   +   +   +   +---+   +   +   +   +---+   +   +---+
|   |                   |           =       |       |   |   |
+---+   +   +   +   +   +-=-+-D-+---+   +   +-D-+-=-+   +---+
|                                   |                       |
+   +   +   +   +   +   +   +   +   +   +   +   +   +   +   +
|                                                   |       |
+   +   +---+---+   +---+   +   +   +   +---+   +---+---+   +
|    S                      |           |   |   C    E  |   |
+---+   +   +   +---+   +   +   +   +   +---+   +---+---+   +
|   |           |   |                               |       |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 6
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSTTTTSSSSSS
SSSSSTTTTSSSSSS
SSSSSTTTTSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS

walls 2
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS

walls 3
SSSSMMMSSSSSSSS
SSSSMMMSSSSSSSS
SSSSMMMSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS

walls 4
SSSSSSSSSSSSMMM
SSSSSSSSSSSSMMM
SSSSSSSSSSSSMMM
SSSSSSSSSSSSSSS
SWWWWWWWWWWWWWS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSWWW
SSSSSSSSSSSSWWW
SSSSSSSSSSSSWWW

walls 5
SSFSSSSSSSSSFFS
SFFSSSSSSSSSFFF
FFFSFFWWWFFFFFF
FFFFFFWWWFFWWFF
SFFFFFWWWFFWWFS
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFSFFFF
SFFFSFFFFFFFFFF

walls 6
AAAAASSSSSAAAAA
AAAAAAAAAAAAAAA
AAAAAAAWAAAAAAA
AAAAAAAWAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

lights 1
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx

lights 2
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx

lights 3
xxxx---xxxxxxxx
xxxx---xxxxxxxx
xxxx---xxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx
xxxxxxxxxxxxxxx

lights 4
xxxxxxxxxxxx...
xxxxxxxxxxxx...
xxxxxxxxxxxx...
xxxxxxx.xxxxxxx
x-------------x
xxxxxxxxxxxxxxx
xxxxxxxxxxxx---
xxxxxxxxxxxx---
xxxxxxxxxxxx---

lights 5
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 6
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 1
...............
...........~...
...........~...
.....~~~~..~...
..~~~~~~~~~~...
..~..~~~~..~...
..~........~...
..~~~~...~~~...
.....~.........

water 2
...............
..~~~..~...~~~.
..~.~..~.....~.
..~.~..~.....~.
..~~~~~~~~...~.
..~.~~~~.~~~~~.
..~.~.~~.~.....
..~~~~~~~~.....
...............

water 3
....~~~~.......
....~~~~.~~~~~.
.~~~~~~..~...~.
.~.~.~...~~~.~.
.~.~.~.......~.
.~.~~~~~~~~~~~.
.~...~.~...~...
.~~~~~~~...~...
...............

water 4
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 5
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 6
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 1
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 2
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 3
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 4
...............
..n............
...............
...............
...............
...............
...............
...............
...............

ceiling 5
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 6
...............
...............
...............
...............
...............
...............
...............
...............
...............

sounds
dripping 6,3,6 14
dripping 5,2,7 14
dripping 6,1,5 14
wind 8,5,7 16

signs
board 9,5,6 north Mine number four. Closed: the lower galleries are flooded
note 13,5,4 north The pumps still work. Whoever goes down, start with the one on top
plaque 13,4,2 west Pump one. It empties the second gallery
plaque 7,3,3 east Pump two. It empties everything below

triggers
take 15,4,1 drain 12,3,8 12
take 15,4,1 light 12,3,8 failing
take 15,4,1 sound 13,4,2 machine
take 15,4,1 say The pump starts. The second gallery is emptying
take 5,3,1 drain 3,1,8 12
take 5,3,1 light 8,2,2 dim
take 5,3,1 sound 7,3,2 machine
take 5,3,1 say The second pump starts. The water goes down to the bottom
step 8,2,4 appear 3,2,2
take 8,1,4 flood 12,3,8 15
take 8,1,4 close 4,1,5 east
take 8,1,4 open 9,1,5 east
take 8,1,4 light 12,3,8 off
take 8,1,4 appear 6,4,3
take 8,1,4 sound 8,1,4 thunder
take 8,1,4 say The pumps have stopped. The water is coming back!

objects
crate 10,5,4 west 3
barrel 10,5,3 west 1
crate 6,5,4 east 2
barrel 6,5,5 east 2
crate 11,5,4 east 1
lamp 8,3,6 up 4
lamp 11,3,6 up 5
lamp 6,3,8 up 4
lamp 3,3,8 up 4
lamp 14,3,4 up 5
lamp 12,3,2 up 4
lamp 2,3,4 up 4
lamp 8,1,5 up 4
crate 13,4,9 south 2
barrel 13,4,7 north 1
crate 3,4,5 south 1
barrel 9,4,5 north 2
crate 11,4,5 south 3
crate 13,4,1 north 2
crate 14,4,1 north 1
crate 15,4,1 east 4
vine 3,2,2 north 3
vine 7,4,2 north 3
vine 9,4,2 south 5
barrel 14,4,2 east 5
bush 3,5,2 east 4
vine 10,3,3 east 5
barrel 4,4,3 west 6
tree 3,5,3 east 7
shelf 8,5,3 north 2
tree 15,5,3 east 2
vine 3,2,4 west 3
vine 6,3,4 east 2
vine 12,3,4 south 3
vine 6,4,4 west 1
tree 2,5,4 east 2
tree 3,5,4 west 5
picture 9,5,4 east 7
vine 5,2,5 south 3
vine 6,2,5 south 1
vine 10,2,5 east 4
vine 14,2,5 east 6
crate 5,4,5 south 6
crate 10,4,5 south 6
crate 13,4,5 south 4
crate 7,5,5 north 4
shelf 9,5,5 south 5
bush 11,5,5 east 2
shelf 12,5,5 west 6
vine 13,2,6 south 2
vine 2,3,6 west 2
vine 8,3,6 north 5
vine 14,3,6 south 6
vine 8,4,6 west 2
tree 10,5,6 west 3
vine 7,2,7 west 2
vine 2,3,7 east 6
barrel 12,4,7 east 4
bush 1,5,7 west 2
tree 3,5,7 south 4
bush 4,5,7 south 2
bush 6,5,7 south 2
tree 13,5,7 south 1
bush 14,5,7 west 1
tree 15,5,7 east 5
vine 10,1,8 north 5
vine 11,1,8 south 4
vine 12,1,8 south 5
vine 3,2,8 west 5
vine 4,2,8 north 1
vine 9,2,8 south 3
vine 7,4,8 north 3
bush 1,5,8 west 2
tree 3,5,8 north 3
tree 6,5,8 north 7
tree 8,5,8 west 6
bush 10,5,8 east 5
tree 12,5,8 west 4
crate 13,4,9 west 3
tree 2,5,9 west 2
tree 3,5,9 south 2
tree 12,5,9 south 6
tree 13,5,9 south 2
tree 14,5,9 north 5
sconce 5,3,1 north 6
sconce 8,3,1 north 6
lamp 8,4,1 up 4
drain 13,4,1 down 5
lamp 14,4,1 up 1
lamp 15,4,1 up 4
sconce 12,1,2 west 4
sconce 5,2,2 north 6
lamp 13,2,2 up 6
lamp 5,3,2 up 4
lamp 13,3,2 up 6
lamp 8,4,2 up 6
drain 13,4,2 down 3
drain 14,4,2 down 5
sconce 15,4,2 east 4
lamp 3,2,3 up 4
sconce 5,2,3 east 6
sconce 14,2,3 east 6
sconce 4,3,3 east 6
lamp 6,3,3 up 5
lamp 10,4,3 up 5
lamp 13,4,3 up 1
lamp 15,4,3 up 2
lamp 8,5,3 up 2
lamp 6,1,4 up 6
lamp 7,1,4 up 6
sconce 3,2,4 east 4
sconce 14,2,4 east 5
lamp 12,3,4 up 6
lamp 6,4,4 up 4
sconce 9,5,4 north 1
sconce 5,1,5 south 4
lamp 4,2,5 up 4
sconce 6,2,5 north 5
sconce 7,2,5 north 5
lamp 6,3,5 up 4
lamp 9,4,5 up 4
lamp 10,4,5 up 5
sconce 3,1,6 east 4
sconce 7,1,6 south 5
lamp 8,1,6 up 4
lamp 9,1,6 up 5
lamp 6,2,6 up 6
lamp 8,2,6 up 6
lamp 4,3,6 up 5
lamp 10,3,6 up 5
sconce 14,3,6 east 5
lamp 4,4,6 up 6
outlet 8,4,6 east 3
sconce 3,2,7 west 6
sconce 8,3,7 east 4
lamp 12,3,7 up 4
sconce 4,4,7 east 6
lamp 5,1,8 up 4
lamp 11,1,8 up 6
sconce 4,2,8 south 5
lamp 6,2,8 up 5
lamp 10,2,8 up 5
sconce 3,3,8 north 4
sconce 8,3,8 east 5
sconce 6,4,8 north 5
sconce 9,4,8 north 5
outlet 11,4,8 north 6
lamp 12,4,8 up 4
lamp 13,4,8 up 6
puddle 8,4,2 down 6
puddle 13,4,3 down 4
puddle 14,4,3 down 6
puddle 2,5,3 down 3
puddle 13,5,3 down 2
puddle 10,5,4 down 3
puddle 4,4,6 down 6
puddle 8,4,6 down 4
puddle 4,4,7 down 2
puddle 8,4,7 down 2
puddle 2,5,7 down 1
puddle 8,5,7 down 1
puddle 13,5,7 down 4
puddle 6,4,8 down 2
puddle 11,4,8 down 3
puddle 15,5,8 down 4

characters
robot 13,5,2
critter 2,4,2
explorer 12,5,3
robot 5,4,5
critter 4,5,7
explorer 11,5,4
robot 15,5,9
critter 14,5,7
explorer 4,4,8
robot 9,5,4
)";

// El hospital. Cada cosa que se coge apaga una parte, y en ella aparece alguien: la primera llave, el ala oeste; la segunda, la planta de arriba. La
// palanca del generador, en el sótano, da corriente a la puerta de la ambulancia, pero también abre el depósito.
const char* const kHospitalDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# levers: the keys that are levers: pulling one opens its door from afar.
# fog: . clear, ~ foggy: nobody sees far through it.
# gas: . clean air; g green, y yellow and v violet toxic gas: whoever breathes it without a mask loses hearts.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# i an innocent person, in hiding: a guard who finds them kills them.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The hospital
tip: Nobody has worked here for years, and there is light. The ambulance is at the back, but its door is electric.
seed: h76
gravity: yes
music: calm
clever: yes
levers: c
guard 1: route 14,2,10 14,2,5 14,2,9 9,2,9 7,2,11
hunter 2: random
guard 3: random

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |V        3 |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+   +   +   +   +---+---+---+---+
|   |   |               |   |  ^|   |               |   |   |   |   |
+---+---+   +---+   +   +---+   +---+   +---+---+   +---+---+---+---+
|   |   |*          |   |   |   |   |               |   |   |   |   |
+---+---+   +   +   +   +---+   +---+   +   +   +   +---+---+---+---+
|   |   |               |   |   |   |               |   |   |   |   |
+---+---+---+   +---+   +---+   +---+-D-+---+-=-+-&-+---+---+---+---+
|   |   |   |                                           |   |   |   |
+---+---+---+   +---+---+---+---+   +---+---+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+   +---+---+---+---+   +---+---+---+---+   +---+---+---+
|   |   |   |                       |   |   |   |           |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+   +---+   +---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |        c  |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |    E                  |   |   |
+---+---+---+---+---+---+---+---+---+   +   +---+---+   +   +---+---+
|   |   |   |   |   |   |   |   |   |       |   |   |           |   |
+---+---+---+---+---+---+---+---+---+---+   +---+---+---+   +   +---+
|   |   |   |   |   |   |   |   |   |   |                       |   |
+---+-=-+-=-+---+-=-+---+---+---+---+---+-=-+---+-=-+-C-+-=-+-=-+---+
|   =a      =   D       |   |   |T          |K      D   |      ^|   |
+---+   +   +   +---+   +---+---+   +---+   +   +   +   +   +   +---+
|   |       D   |       |   |   |i  |   |   D       =   D       |   |
+---+   +---+   +---+   +---+---+   +---+   +---+---+   +   +   +---+
|   |       =           |   |   |           |       =   =       |   |
+---+   +   +   +   +   +---+   +---+---+   +   +   +   +---+---+---+
|   =   |   D   |    P  |   |   |   |   |   |   |   D 1 |       =   |
+---+   +   +   +---+---+---+-B-+---+---+-D-+   +   +   +---+   +---+
|   |       |   |*   K  |           |  ^    |!      |           |   |
+---+---+---+   +---+-?-+   +   +   +   +   +---+---+   +   +   +---+
|   =       |           D                   D           |       =   |
+---+   +   +   +---+---+---+---+   +---+   +---+---+   +---+---+---+
|   |   |       =       |   |   |           D       =   D       |   |
+---+   +   +   +   +   +   +---+   +   +   +   +   +   +   +   +---+
|   =       | 2 D       |                   |           =    *  =   |
+---+-=-+-=-+---+-=-+---+---+---+-D-+---+-=-+---+-=-+---+-=-+-=-+---+
|   |   |   |                            i              |   |   |   |
+---+---+---+   +   +---+---+   +   +   +---+---+   +   +---+---+---+
|   |   |           |   |                   |   |           |   |   |
+---+---+---+---+   +---+   +---+   +---+   +---+   +---+---+---+---+
|   |   |   |   |                S                  |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+-=-+-=-+---+-=-+---+-=-+-=-+-=-+-=-+-=-+---+-=-+---+-=-+-=-+---+
|   =           |                       |           |       |   =   |
+---+   +   +   +   +   +   +   +---+   +   +---+   +   +   +   +---+
|   |   |           |       |                                   |   |
+---+   +   +   +   +   +   +   +   +   +   +   +   +   +---+   +---+
|   |           |           |           |           |           |   |
+---+-=-+-D-+---+-=-+-D-+---+-=-+-D-+---+---+-D-+-=-+   +---+---+---+
|   =                                                           =   |
+---+-D-+-=-+---+-D-+---+---+-A-+-=-+   +---+---+-D-+-=-+---+-D-+---+
|   |               |   |i          |   |   |   |       |       |   |
+---+   +---+   +   +---+-=-+-D-+-=-+---+---+---+   +   +   +   +---+
|   =           |   |   |                   |   |               =   |
+---+   +   +   +   +---+   +   +---+   +   +---+   +---+   +   +---+
|   |       |       |   |                b  |   |           |   |   |
+---+---+   +   +   +---+   +   +   +---+   +---+   +   +   +   +---+
|   =*              |   |                   |   |H       !      =   |
+---+-=-+-=-+---+-=-+---+-=-+-=-+-=-+-=-+-=-+---+-=-+---+-=-+-=-+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSSS
SSSSSSSSSTTTTSSSS
SSSSSSSSSTTTTSSSS
SSSSSSSSSTTTTSSSS
SSSSSSSSSTTTTSSSS
SSSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSSS
SSSSSSSSSSSSMMMSS
SSSSSSSSSSSSMMMSS
SSSSSSSSSSSSMMMSS
SSSSSSSSSSSSSSSSS

walls 2
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFMMFFFF
FFFFFFFFFFFFFFFFF
FTTTTTTTWWWTTTTTF
FTTTTTTTWWWTTTTTF
FTTTTTTTWWWTTTTTF
FTTTTTTTWWWTTTTTF
FTTTTTTTTTTTTTTTF
FTTTTTTTTTTTTTTTF
FTTTTTTWTTTTTTTTF
FTTTTTTTTTTTTTTTF
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF
FFFFFFFFFFFFFFFFF

walls 3
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
ATTTTTTTTTTTTTTTA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAAAA

lights 1
.................
.................
.................
.xxxxxxxxxxxxxxx.
.xxxxxxxx----xxx.
.xxxxxxxx----xxx.
.xxxxxxxx----xxx.
.xxxxxxxx----xxx.
.xxxxxxxxxxxxxxx.
.xxxxxxxxxxxxxxx.
.xxxxxxxxxxx~~~x.
.xxxxxxxxxxx~~~x.
.xxxxxxxxxxx~~~x.
.................

lights 2
xxxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxxx
.................
.................
.......x.........
.......x.........
....xx...........
.................
.................
.................
xxxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxxx
xxxxxxxxxxxxxxxxx

lights 3
.................
.................
.................
.................
.................
.................
.................
.----.......xxxx.
.----.......xxxx.
.----.......xxxx.
.----.......xxxx.
.................
.................
.................

lights 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

fog 1
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

fog 2
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
..~~~~~~~~~~~~~..
..~~~~~~~~~~~~~..

fog 3
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

fog 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

gas 1
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

gas 2
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

gas 3
.................
.................
.................
.................
.................
.................
.................
.................
........vvv......
........vvv......
.........vv......
.................
.................
.................

gas 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 1
.................
.................
.................
.................
.................
..---............
..-..............
.................
.................
.................
.................
.................
.................
.................

water 2
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 3
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

water 4
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................
.................

sounds
clock 9,2,10 10
dripping 4,1,7 14
wind 9,2,13 16

signs
board 10,2,12 north General Hospital. Closed
plaque 7,2,8 north West wing: wards. East wing: X-rays. Upstairs: surgery
note 6,2,11 south Night shift: if the lights go out, stay where you are. Count to ten. Do not call anybody
plaque 7,3,7 south Surgery. Mask on
plaque 9,1,9 north Mortuary. Knock before you come in
plaque 14,1,10 east Emergency generator

triggers
take 2,2,4 light 4,2,9 off
take 2,2,4 light 2,2,4 off
take 2,2,4 light 5,2,11 off
take 2,2,4 appear 4,2,11
take 2,2,4 sound 4,2,9 thunder
take 2,2,4 say The lights of the west wing go out. Somebody is standing at the end of the corridor
take 11,3,10 light 8,3,7 off
take 11,3,10 light 9,3,5 off
take 11,3,10 light 11,3,10 off
take 11,3,10 light 9,2,11 off
take 11,3,10 close 9,3,7 east
take 11,3,10 sound 9,3,7 bell
take 11,3,10 say Now the ones upstairs. Somebody is turning them off, one by one
take 15,1,13 open 13,1,8 south
take 15,1,13 appear 12,1,5
take 15,1,13 light 4,2,9 failing
take 15,1,13 light 9,2,11 failing
take 15,1,13 light 14,2,9 failing
take 15,1,13 sound 14,1,11 machine
take 15,1,13 say The generator coughs and starts. The ambulance door has power, and so do the ones in the mortuary

objects
bed 2,2,6 west 2
bed 2,2,8 west 3
bed 3,2,8 south 2
bed 2,2,9 north 3
bed 2,2,10 west 2
bed 6,2,4 north 3
bed 5,2,7 south 2
bed 5,2,10 north 2
bed 6,2,10 east 3
bed 16,2,6 south 2
bed 4,3,4 east 3
bed 3,3,5 west 2
bed 7,3,5 east 2
bed 8,3,5 west 3
bed 9,3,5 north 1
bed 13,3,4 east 2
bed 11,3,4 west 3
bed 12,3,5 north 2
bed 2,3,8 west 4
bed 2,3,10 west 5
bed 4,3,8 north 6
bed 5,3,10 east 4
bed 7,3,10 west 2
bed 10,1,6 west 2
bed 11,1,6 south 2
bed 12,1,6 south 2
bed 13,1,7 east 2
bed 11,1,5 north 2
bed 9,1,11 south 1
bed 4,1,10 west 3
crate 12,2,6 west 3
shelf 5,2,8 west 1
shelf 5,2,8 north 3
crate 6,2,8 east 2
barrel 13,1,11 west 4
barrel 13,1,12 west 1
crate 15,1,11 north 2
mirror 6,2,5 east 1
mirror 13,2,5 south 4
mirror 15,2,9 south 2
puddle 5,1,8 down 1
puddle 9,1,9 down 2
lamp 9,3,10 up 3
bed 2,2,5 west 1
bed 2,2,8 south 1
bed 3,2,9 north 1
bed 3,2,11 east 1
bed 6,2,7 south 1
bed 12,2,5 south 1
bed 2,3,5 west 1
tree 10,2,1 north 4
tree 13,2,1 south 4
bush 11,2,2 east 4
bush 14,2,3 north 5
mirror 9,2,4 north 5
shelf 10,2,4 south 5
crate 11,2,4 east 1
plant 12,2,4 north 2
picture 12,1,5 north 4
plant 13,1,5 east 1
plant 3,2,5 south 1
plant 4,2,5 east 4
shelf 9,2,5 west 4
plant 16,2,5 east 2
plant 2,3,5 east 2
plant 5,3,5 east 1
plant 15,3,5 south 1
plant 16,3,5 east 2
plant 13,1,6 east 1
vase 5,2,6 north 2
shelf 9,2,6 south 5
shelf 11,2,6 east 3
plant 2,3,6 west 6
mirror 14,3,6 west 6
vase 4,1,7 north 1
barrel 8,1,7 west 3
plant 12,1,7 north 2
plant 3,2,7 west 6
picture 6,2,7 east 11
picture 8,2,7 west 14
picture 13,2,7 west 12
vase 14,2,7 east 4
mirror 15,2,7 west 4
plant 4,3,7 north 1
plant 6,3,7 south 1
plant 12,3,7 south 1
vase 6,1,8 east 4
plant 10,1,8 west 6
plant 11,1,8 south 3
plant 13,1,8 east 3
plant 9,2,8 east 3
plant 10,2,8 west 5
plant 14,2,8 west 1
picture 15,2,8 north 10
vase 5,3,8 east 3
plant 7,3,8 north 5
plant 15,3,8 north 2
vine 7,1,9 south 4
vine 8,1,9 south 1
vase 10,1,9 south 2
vine 11,1,9 north 1
vine 13,1,9 south 4
picture 3,2,9 east 17
plant 4,2,9 west 4
plant 5,2,9 south 2
plant 6,2,9 south 3
plant 8,2,9 south 2
picture 10,2,9 south 19
vase 13,2,9 north 4
plant 14,2,9 east 5
plant 15,2,9 west 3
vase 16,2,9 south 4
plant 5,3,9 east 5
vase 10,3,9 north 2
barrel 9,1,10 east 4
vase 10,2,10 north 2
picture 9,3,10 north 20
vase 10,3,10 south 2
vase 13,3,10 west 3
vase 7,1,11 north 1
crate 14,1,11 south 3
crate 15,1,11 east 3
plant 4,2,11 west 2
vase 8,2,11 north 6
mirror 10,2,11 south 4
plant 12,2,11 west 2
vase 4,3,11 south 4
mirror 10,3,11 north 2
plant 14,3,11 south 1
crate 15,1,12 east 1
bush 6,2,12 north 6
tree 14,2,12 east 7
barrel 13,1,13 west 1
bush 5,2,13 east 2
bush 8,2,13 south 5
tree 10,2,13 south 5
tree 11,2,13 east 3
tree 13,2,13 west 7
bush 14,2,13 south 4
tree 15,2,13 east 1
bush 6,2,14 south 6
bush 7,2,14 south 1
tree 11,2,14 south 2
drain 4,2,4 down 2
outlet 6,2,4 east 3
sconce 10,2,4 north 1
lamp 11,2,4 up 2
lamp 13,2,4 up 9
drain 14,2,4 down 5
sconce 15,2,4 west 8
drain 2,3,4 down 1
lamp 5,3,4 up 3
lamp 6,3,4 up 2
drain 15,3,4 down 3
lamp 5,2,5 up 4
drain 13,2,5 down 6
drain 15,2,5 down 3
lamp 2,3,5 up 1
drain 5,3,5 down 3
sconce 8,1,6 north 4
lamp 11,1,6 up 5
lamp 12,1,6 up 5
drain 13,1,6 down 1
lamp 2,2,6 up 2
lamp 8,2,6 up 4
sconce 10,2,6 south 1
sconce 4,3,6 south 3
lamp 9,3,6 up 7
lamp 10,3,6 up 2
sconce 16,3,6 east 3
outlet 5,1,7 east 4
sconce 10,1,7 west 5
sconce 11,1,7 north 4
lamp 3,2,7 up 1
drain 5,2,7 down 4
sconce 8,2,7 east 4
lamp 2,3,7 up 1
lamp 9,3,7 up 1
drain 16,3,7 down 6
lamp 5,1,8 up 6
lamp 8,1,8 up 4
lamp 10,1,8 up 6
lamp 11,1,8 up 6
drain 5,2,8 down 5
sconce 9,2,8 north 1
drain 11,2,8 down 3
sconce 12,2,8 west 8
lamp 5,3,8 up 6
sconce 7,3,8 west 9
outlet 4,1,9 west 3
lamp 8,1,9 up 5
lamp 5,2,9 up 1
lamp 6,2,9 up 9
lamp 10,2,9 up 2
drain 13,2,9 down 2
lamp 4,3,9 up 5
lamp 9,3,9 up 6
sconce 13,3,9 west 4
sconce 14,3,9 south 5
lamp 3,2,10 up 7
sconce 6,2,10 north 1
lamp 7,2,10 up 2
sconce 16,2,10 north 3
lamp 2,3,10 up 5
lamp 3,3,10 up 4
sconce 4,3,10 west 6
lamp 11,3,10 up 3
lamp 13,3,10 up 5
sconce 14,3,10 north 4
lamp 4,1,11 up 6
sconce 5,1,11 north 5
lamp 4,2,11 up 2
drain 5,2,11 down 3
sconce 8,2,11 south 7
lamp 10,2,11 up 8
drain 12,2,11 down 4
lamp 13,2,11 up 1
lamp 16,2,11 up 2
lamp 2,3,11 up 6
lamp 10,3,11 up 8
drain 13,3,11 down 1
lamp 14,3,11 up 4
sconce 13,1,12 east 2
sconce 15,1,13 east 4
puddle 2,2,4 down 6
puddle 6,2,4 down 5
puddle 12,2,4 down 6
puddle 6,3,4 down 3
puddle 7,3,4 down 4
puddle 14,2,6 down 5
puddle 5,1,7 down 1
puddle 13,1,7 down 5
puddle 6,2,7 down 3
puddle 6,1,8 down 3
puddle 7,1,9 down 2
puddle 12,2,9 down 3
puddle 2,3,9 down 2
puddle 7,3,9 down 6
puddle 4,1,10 down 1
puddle 11,2,11 down 3
puddle 4,2,12 down 3
puddle 9,2,12 down 4
puddle 15,1,13 down 6

characters
explorer 12,3,7
robot 4,3,4
critter 8,1,8
explorer 4,1,7
robot 14,3,4
critter 10,3,7
explorer 13,1,5
robot 9,3,5
critter 12,3,6
explorer 2,3,5
)";

// La estación espacial, sin gravedad. La palanca del puente trae los meteoritos: el paso a los motores se cierra y hay que ir por fuera, desde el
// invernadero. La del reactor abre un atajo hasta la cápsula, y por él viene alguien.
const char* const kStationDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# flyer 1: like guard 1, but it also flies up and down the shaft of a freight lift, and shoots through it.
# levers: the keys that are levers: pulling one opens its door from afar.
# gas: . clean air; g green, y yellow and v violet toxic gas: whoever breathes it without a mask loses hearts.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# m a gas mask; if there is gas and no mask in the drawing, you carry it from the start.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle, snow or space: what the fields and the landscape are like. Without it, meadow.
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# music 1: another one in some cells of floor 1: s silence, h heavy, t thrash, d doom, c calm; . the one of the level.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The space station
tip: Nobody answers on the radio. The escape pod is under the hub, but it needs power. Start in the laboratory.
seed: h77
gravity: no
land: space
music: calm
clever: yes
levers: b c
flyer 1: route 8,2,8 10,3,7 7,4,6
spider 2: route 9,4,12 6,4,10 6,3,12 10,3,12
hunter 3: random
shooter 4: still only-nightmare

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |           |   |
+---+---+---+---+---+---+---+-=-+---+---+---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+   +---+   +---+
|   |   |   |   |   |   =      C    |   |   |      B    |   |
+---+---+---+---+---+---+   +---+---+---+---+   +---+   +---+
|   |   |   |   |   |   |E      |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |    c      |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |               |  ^   ^   ^|   |   |  ^ !  |  ^|   |
+---+---+   +---+---+   +   +   +   +---+---+---+   +   +---+
|   |   |       |   |   ?  ^       ^&     3             |   |
+---+---+---+   +---+   +   +   +   +---+---+   +---+---+---+
|   |   |*   !      |   |  ^  1^   ^|   |   |   |   |  ^|   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+-=-+---+-=-+---+-=-+---+---+---+---+---+
|   |   |   |   |   |a      |        P  |   |   |   |   |   |
+---+---+---+---+---+   +   +   +   +   +---+---+---+---+---+
|   |   |   |   |   =       |           =   |   |   |   |   |
+---+---+---+---+---+   +   +   +---+---+---+---+---+---+---+
|   |   |   |   |   |                   |   |   |   |   |   |
+---+---+---+---+---+---+---+-D-+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |  ^   ^   ^|   |   |   |   |   |   |
+---+---+---+---+-=-+---+   +---+   +-=-+---+   +---+   +---+
|   |       D              ^|   |  ^                   D=   |
+---+-D-+---+---+-=-+---+   +---+   +-=-+---+   +---+   +---+
|   |   |   |   |   |   |  ^   ^   ^|   |   |           |   |
+---+   +---+---+---+---+---+   +---+---+---+-=-+---+---+---+
|       |   |   |   |   |   |   |   |   |   |   |   |   |   |
+   +---+---+---+---+---+-=-+-D-+---+---+---+---+---+---+---+
|   |   |   |   |   |  ^            |  ^|   |   |   |   |   |
+   +---+---+---+---+   +---+   +   +   +---+---+---+---+---+
|S  |   |   |   |   =          ^       ^|   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+   +---+---+---+---+---+
|   |   |   |   |   |  ^       ^        |   |   |   |   |   |
+---+---+---+---+---+---+-=-+---+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+-=-+---+-=-+---+---+---+---+---+---+---+---+---+---+
|   |   |*      |K  |   |           =   |   |   |   |   |   |
+---+---+-D-+---+-D-+---+   +   +   +---+---+---+---+---+---+
|   |   =                      A    |   |   |   |   |  ^|   |
+---+---+---+-D-+---+-D-+   +   +   +---+---+---+---+---+---+
|   |   |       |   |m  |           =   |   |   |   |   |   |
+---+---+-=-+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+-=-+-=-+-=-+-=-+-=-+---+---+---+---+---+
|   |   |   |   |   =           |       =   |   |   |   |   |
+---+---+---+---+---+   +   +   +   +   +---+---+---+---+---+
|   |   |   |   |   =       |           &      ^|   |   |   |
+---+---+---+---+---+   +   +   +---+   +---+   +---+---+---+
|   |   |   |   |   =*            2     =   |   |   |   |   |
+---+---+---+---+---+-=-+-=-+-=-+-=-+---+---+   +---+---+---+
|   |   |   |   |   |   |   |   |   |H          |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 5
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+-=-+-=-+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   =           =   |   |   |   |   |   |
+---+---+---+---+---+-=-+   +---+   +-=-+---+---+---+---+---+
|   |   |   |   |   =b                  =   |   |   |   |   |
+---+---+---+---+---+   +---+   +---+   +---+---+---+---+---+
|   |   |   |   |   =     4          V  =   |   |   |   |   |
+---+---+---+---+---+-=-+   +   +   +-=-+---+---+---+   +---+
|   |   |   |   |   |   =           =   |   |   |   |   |   |
+---+---+---+---+---+---+-=-+-=-+-=-+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |           |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |*          |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAMMMA
AAAAAAATAAAMMMA
AAAAAATTTAAMMMA
AAAAAATTAAAMMMA
AAAAAAAAAAAMMMA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 2
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAMMMMTTTAAMMMA
AAMMMMTTTMMMMMA
AAMMMMTTTAAMMMA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 3
AAAAAAAAAAAAAAA
AAAAATTTTTAAAAA
AAMMATTTTTAMMAA
AAAAATTTTTAAAAA
AAAAAAATAAAAAAA
AAAAAATTTAAMMMA
ATTTTTTMTTTMMMA
AAAAAATTTAAMMMA
AAAAAAATAAAAAAA
AAAAATTTTTAAAAM
AAAAATTTTTAAAAM
MMAAATTTTTAAAAA
MMAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AATTTTTTTAAAAAA
AATTTTTTTAAAAAA
AATTTTTTTAAAAAA
AAAAAAAAAAAAAAA
AAAAATTTTTAAAAA
AAAAATTTTTAAAAA
AAAAATTTTTAAAAA
AAAAAAAAAAAAAAA

walls 5
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAATTTAAAAAA
AAAAATTTTTAAAAA
AAAAATTTTTAAAAA
AAAAAATTTAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

lights 1
...............
...............
...............
...............
...........~~~.
...........~~~.
...........~~~.
...........~~~.
...........~~~.
...............
...............
...............
...............

lights 2
...............
...............
...............
...............
...............
..xxxx.....xxx.
..xxxx...xxxxx.
..xxxx.....xxx.
...............
...............
...............
...............
...............

lights 3
...............
...............
...............
...............
...............
...........---.
.-----...-----.
...........---.
.......-.......
...............
...............
...............
...............

lights 4
...............
...............
...............
...............
...............
..----.........
..----.........
..----.........
...............
...............
...............
...............
...............

lights 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

gas 1
...............
...............
...............
...............
...........ggg.
...........g.g.
...............
.............g.
.............g.
...............
...............
...............
...............

gas 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

gas 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

gas 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

gas 5
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 1
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 3
...............
...............
...............
...............
...............
...............
...............
.s.............
ss.............
s..............
s..............
...............
...............

music 4
...............
...............
...............
...............
...............
...............
.............s.
...............
...............
...............
..........ss...
...........s...
.........sss...

music 5
...............
...............
...............
...............
...............
...............
.............s.
.............s.
...........sss.
...........s.s.
...........s.s.
...........sss.
...............

sounds
machine 13,3,8 12
machine 13,1,5 12

signs
plaque 4,3,7 south Down: the pod. Up: the bridge. Follow the arrows, if you find any
note 4,4,8 south Day 212. The plants are fine. It is what lives in them that worries me
plaque 8,5,6 north Reactor controls. Do not touch in a meteor shower
plaque 13,2,7 south The reactor. Mask on
plaque 8,2,6 north Escape pod

triggers
take 6,5,6 close 10,3,7 east
take 6,5,6 open 10,4,11 east
take 6,5,6 light 8,4,7 failing
take 6,5,6 light 8,3,6 failing
take 6,5,6 sound 11,3,7 thunder
take 6,5,6 say Meteors! The way to the engines is blocked. Go around, on the outside
step 12,5,9 sound 12,5,9 thunder
take 13,1,9 open 9,2,7 east
take 13,1,9 appear 11,2,7
take 13,1,9 light 13,2,7 on
take 13,1,9 light 8,2,6 on
take 13,1,9 sound 13,2,7 machine
take 13,1,9 say The pod has power. The service duct to the hub is open. And something is coming through it

objects
plant 6,3,10 north 3
plant 6,3,12 south 4
plant 6,3,10 west 5
plant 8,3,12 south 3
plant 9,3,10 north 1
plant 10,3,12 east 4
plant 9,3,11 south 2
plant 7,3,11 north 4
plant 7,3,11 south 5
plant 7,4,11 east 5
plant 8,4,10 east 3
plant 9,4,10 west 1
plant 9,4,11 south 4
vine 8,4,11 west 1
vine 9,3,12 north 2
shelf 9,3,2 north 1
shelf 7,3,4 south 2
shelf 10,3,4 south 3
crate 9,3,4 north 4
picture 5,4,6 east 11
mirror 6,4,8 south 1
crate 3,2,6 west 2
crate 4,2,6 north 5
crate 6,2,8 south 3
crate 6,2,6 north 1
barrel 3,2,7 west 2
barrel 4,2,8 south 5
crate 7,3,3 east 3
plant 9,3,3 south 6
crate 10,3,3 south 4
plant 9,3,4 south 6
crate 10,3,4 east 1
crate 13,1,5 south 4
crate 14,1,5 east 2
plant 8,3,5 east 6
barrel 6,2,6 east 6
plant 9,2,6 north 6
crate 12,2,6 west 1
picture 8,3,6 south 2
crate 4,4,6 east 3
plant 7,5,6 south 3
crate 9,5,6 south 4
plant 8,1,7 south 6
mirror 9,1,7 east 2
barrel 12,1,7 west 2
crate 13,1,7 south 2
crate 10,2,7 north 6
crate 12,2,7 north 6
plant 3,3,7 south 3
crate 13,3,7 south 4
crate 4,4,7 north 5
plant 5,4,7 south 6
picture 9,5,7 north 16
crate 8,1,8 east 4
crate 12,1,8 west 5
barrel 3,2,8 west 3
crate 5,2,8 south 5
crate 6,2,8 west 2
plant 8,2,8 south 6
crate 9,2,8 south 3
crate 14,2,8 south 3
crate 2,3,8 east 4
crate 3,4,8 north 6
picture 8,4,8 south 10
crate 13,1,9 south 1
crate 13,5,9 north 3
barrel 14,5,9 east 5
barrel 12,4,11 north 3
crate 9,4,12 north 2
barrel 12,4,12 west 5
crate 12,5,12 north 3
crate 14,5,12 south 3
barrel 10,4,13 west 1
lamp 8,3,2 up 6
lamp 9,3,2 up 3
sconce 10,3,2 east 3
lamp 6,3,3 up 9
lamp 7,3,3 up 3
outlet 8,3,3 west 2
lamp 9,3,3 up 3
drain 8,3,4 down 4
drain 13,1,5 down 2
outlet 14,1,5 north 4
sconce 8,3,5 west 3
drain 12,1,6 down 2
sconce 14,1,6 east 3
lamp 4,2,6 up 4
outlet 5,2,6 north 2
drain 6,2,6 down 3
drain 8,2,6 down 4
sconce 12,2,6 north 6
sconce 7,3,6 west 2
sconce 14,3,6 north 6
lamp 7,4,6 up 9
lamp 9,5,6 up 2
lamp 7,1,7 up 3
sconce 9,1,7 south 4
outlet 3,2,7 south 4
sconce 6,2,7 west 6
lamp 13,2,7 up 4
lamp 3,3,7 up 5
lamp 6,3,7 up 5
sconce 9,3,7 west 3
sconce 11,3,7 north 5
drain 13,3,7 down 1
sconce 6,4,7 north 6
sconce 7,5,7 north 2
lamp 10,5,7 up 2
sconce 8,1,8 north 1
drain 3,2,8 down 3
drain 4,2,8 down 3
lamp 5,2,8 up 5
sconce 14,2,8 north 4
sconce 12,3,8 west 4
sconce 13,3,8 north 6
lamp 4,4,8 up 5
lamp 7,4,8 up 3
sconce 9,4,8 south 3
lamp 9,5,8 up 3
lamp 13,1,9 up 3
sconce 8,3,9 east 6
drain 8,3,10 down 5
lamp 9,4,10 up 5
lamp 8,4,11 up 7
drain 6,3,12 down 3
outlet 10,3,12 south 5
lamp 6,4,12 up 3
outlet 10,4,12 south 5

characters
explorer 8,4,10
robot 12,4,12
critter 14,2,8
explorer 10,4,12
robot 7,2,6
)";

// La fortaleza, que cierra la campaña con un poco de todo: la puerta cae detrás, una bomba vacía el aljibe donde está la llave, y del foso del coloso
// solo se sale por un pasadizo bajo, por donde no cabe. Se le puede disparar, o inundar el foso con él dentro.
const char* const kFortressDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# shooter 1: like guard 1, but it throws balls of fire from afar.
# boss 1: like guard 1, but much tougher. The exit is closed until it falls.
# levers: the keys that are levers: pulling one opens its door from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# X an axe, Z a plasma rifle, J a rocket launcher. The ammunition is for these too, and a rocket brings down cracked walls.
# O a barrel that explodes when someone shoots it.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# ceiling: v is a crusher, which comes down every few seconds; . is not.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# ceiling: h is the upper part of a tall room: just air where there is no way in, and a balcony where there is.
# lights: . lit, - dim, x dark.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# land: meadow, coast, farm, jungle, snow or space: what the fields and the landscape are like. Without it, meadow.
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# music 1: another one in some cells of floor 1: s silence, h heavy, t thrash, d doom, c calm; . the one of the level.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.
# 'flood': the water rises from the lowest floor it can reach up to the one of that cell, and how many seconds each floor takes.
# 'drain': the water the level starts with goes down, from the highest floor to the one of that cell, and how many seconds each floor takes.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The fortress
tip: The gate only opens inwards. Start with the pump, in the tower on the right, and remember: what is too big does not fit through low places.
seed: h78
gravity: yes
land: snow
music: heavy
clever: yes
levers: a c
shooter 1: route 4,3,11 12,3,11
guard 2: route 11,2,6 7,2,7 13,2,7
boss 3: route 8,1,1 4,1,2 12,1,3

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |*  |   |    K    3  O      |   |!  |   |   |   |
+---+---+---+   +---+   +   +---+   +   +---+   +---+---+---+
|   |   |   |               |   |                      ^|   |
+---+---+---+   +   +---+   +---+   +---+   +   +---+---+---+
|   |   |   &       |   |           |   |       |   |   |   |
+---+---+   +   +   +---+   +   +   +---+   +   +---+---+---+
|   |   |  ^|O                               !  |   |   |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |  ^|   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |  ^|   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+---+---+
|   |                   |   |   |               |   |   |   |
+---+   +---+---+   +   +---+---+   +---+---+   +---+---+---+
|   |       |   |       |   |   |   |   |   |   |   |   |   |
+---+---+   +---+   +   +---+---+   +---+---+   +---+---+---+
|   |  A            |   &                       |   |   |   |
+---+---+   +---+   +   +---+---+---+---+---+---+---+---+---+
|   |       |   |       |   |   |   |   |   |   |   |   |   |
+---+   +   +---+   +   +---+---+---+---+---+---+---+---+---+
|   |       |*       b  |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |           |   |               |   |   |   |   |   |
+---+---+   +---+---+---+   +---+   +   +---+---+---+---+---+
|   |   |E                          |   |   |   |   |   |   |
+---+---+---+-=-+---+---+---+---+---+-C-+---+-=-+---+   +---+
|   |   |        H  |   |   |   |   |                   |   |
+---+---+   +   +   +---+---+---+---+---+---+   +---+   +---+
|   |   |       |*  |   |   |   |   |   |   |T  |   |   =   |
+---+---+   +   +---+---+---+---+---+---+---+   +---+   +---+
|   |   |       |   |   |   |   |   |   |   |        c  |   |
+---+---+-?-+---+---+---+---+-B-+---+---+---+---+---+---+---+
|   |   |V   J   !  |!               P  | 2      K  |   |   |
+---+---+   +---+   +   +---+   +---+   +   +---+   +---+---+
|   |   |!          D                               |   |   |
+---+---+---+-=-+---+-=-+---+-D-+---+-=-+---+---+-=-+---+---+
|   |  ^    |                                   |       |   |
+---+   +   +   +   +---+   +   +   +---+   +---+   +---+---+
|   |       D       |   |           |   |       D       |   |
+---+---+   +---+   +---+   +   +   +---+   +   +   +   +---+
|   |       =                                   =   |  ^|   |
+---+   +   +---+---+---+---+   +---+---+---+---+   +   +---+
|   |       |   |   |   |   |   |   |   |   |   |       |   |
+---+---+---+---+---+---+---+   +---+---+---+---+---+---+---+
|   |                       |   |                       |   |
+---+   +   +   +   +---+   +   +   +   +   +   +   +   +---+
|   |               |   |                               |   |
+---+---+   +   +---+---+   +   +   +---+---+   +   +---+---+
|   |   |       |   |        S          |   |       |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+-=-+---+---+---+---+---+---+---+---+---+-=-+---+---+
|   |       |   |   |   |   |   |   |   |   |   |a      =   |
+---+   +   +---+---+---+---+---+---+---+---+---+---+   +---+
|   =   |   |   |   |   |   |   |   |   |   |   =   |   |   |
+---+   +   +---+---+---+---+---+---+---+---+---+   +   +---+
|   |    *  =   |   |   |   |   |   |   |   |   |       |   |
+---+   +---+---+---+---+---+---+---+---+---+---+   +---+---+
|   |     1                                             |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 4
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
SSCCCCCCCCCCCCS
SSCCCCCCCCCCSCS
SSCCCCCCCCCCCCS
SSCCCCCCCCCCCCS
SSCCCCCCCCCCCCS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS
SSSSSSSSSSSSSSS

walls 2
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFMF
FCCCCCCCCMMMMMF
FCCCCCCCCMMMMMF
FCCCCCCCCMMMMMF
FCCCCCCCCCCCCCF
FCCCCCCCCCCCCCF
FCCFFFFFFFFFCCF
FCCFFFFFFFFFCCF
FCCFFFFFFFFFCCF
FCCCCCCCCCCCCCF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF
FFFFFFFFFFFFFFF

walls 3
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAACCCCCCCCCAAA
AAACCCCCCCCCAAA
AAACCCCCCCCCAAA
AAACCCCCCCCCAAA
ACCAAAAAAAAACCA
ACCAAAAAAAAACCA
ACCAAAAAAAAACCA
ACCAAAAAAAAACCA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

walls 4
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAACCCCCAAAAA
AAAAACCCCCAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA
AAAAAAAAAAAAAAA

lights 1
..xxxxxxxxxx--.
..xxxxxxxxxx--.
..xxxxxxxxxx--.
..xxxxxxxxxx--.
..xxxxxxxxxx--.
...............
......xxxxxx...
.xxxxxxxxxxx...
.xxxxxxxxxxx...
.xxxxxxxxxxx...
.xxxxx.........
.xxxxx.........
...............
...............

lights 2
...............
...............
..xxx....-----.
..xxx....-----.
..xxx..x.-----.
..---..........
..---..........
.--.........--.
.--.........--.
.--.........--.
.--.........--.
...............
...............
...............

lights 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

lights 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 1
...............
...............
...............
...............
...............
...............
...........~...
.~~~~~..~~~~...
.~~.~~..~..~...
.~~~~~~~~~~~...
.~~.~~.........
.~~~~~.........
...............
...............

water 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
.------.------.
...............
...............

water 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

water 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 1
...............
............n..
..n............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 2
...............
...............
..........v....
...............
............v..
...............
...............
...............
...............
...............
...............
...............
...............
...............

ceiling 3
...............
...............
...............
...............
...............
...hhhhhhhhh...
...hhhhhhhhh...
...............
...............
...............
...............
...............
...............
...............

ceiling 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 1
..tttttttttt...
..tttttttttt...
..tttttttttt...
..tttttttttt...
..tttttttttt...
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 2
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 3
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

music 4
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............
...............

sounds
machine 13,3,8 10
wind 8,2,9 16
dripping 4,1,10 12

signs
plaque 14,3,8 north Pump. It empties the cistern
board 9,2,7 south Armory to the left. Sluices to the north, on the other side of the pit
note 5,1,12 south We flooded the pit once, by mistake. It was the only quiet night
plaque 14,2,4 west Sluice. It empties the moat into the pit

triggers
step 8,2,10 close 8,2,11 south
step 8,2,10 sound 8,2,11 thunder
step 8,2,10 say The gate comes down behind you
take 13,3,8 drain 3,1,10 10
take 13,3,8 sound 13,3,8 machine
take 13,3,8 say The pump starts. The cistern is emptying, and its grate is open
take 6,1,12 open 6,1,10 east
take 6,1,12 light 11,2,7 off
take 6,1,12 say A wall opens on the other side. There is an old tunnel behind it
step 8,1,4 close 8,1,4 south
step 8,1,4 appear 8,1,1
step 8,1,4 light 8,1,3 on
step 8,1,4 sound 8,1,4 thunder
step 8,1,4 say It was waiting for you. There is no way back: find a way out where it can't follow
take 14,2,5 flood 8,1,3 10
take 14,2,5 open 3,1,3 east
take 14,2,5 sound 14,2,5 machine
take 14,2,5 say The sluice opens, and the whole moat pours into the pit
fall 8,1,1 light 8,1,3 off
fall 8,1,1 sound 8,1,1 bell
fall 8,1,1 say Silence, at last. Behind the sluices you can smell the snow

objects
snowman 12,2,14 south 2
statue 7,2,8 north 1
statue 9,2,8 north 2
banner 7,2,6 north 2
banner 9,2,6 north 2
armor 7,2,7 south 2
banner 13,2,7 east 3
bed 13,2,6 north 5
bed 11,2,6 north 4
shelf 12,2,6 north 2
crate 5,2,6 east 2
barrel 3,2,7 west 3
shelf 4,2,6 north 1
statue 4,2,5 south 3
banner 3,2,4 west 1
picture 5,2,3 east 14
crate 2,3,10 west 3
barrel 14,3,11 east 2
statue 3,2,1 west 2
snowman 7,2,1 north 3
puddle 4,1,8 down 1
puddle 9,1,10 down 2
barrel 12,2,5 west 2
lamp 9,1,3 up 2
lamp 5,1,3 up 2
sconce 4,1,2 west 1
sconce 12,1,3 east 1
sconce 7,1,1 north 1
sconce 9,1,1 north 2
sconce 12,2,7 south 1
barrel 4,1,1 north 2
banner 12,1,1 north 2
bush 3,2,1 north 4
armor 5,1,2 north 6
banner 7,1,2 east 3
banner 9,1,2 west 2
banner 10,1,2 south 3
armor 14,1,2 north 3
tree 5,2,2 south 7
barrel 7,1,3 west 3
armor 8,1,3 north 2
armor 9,1,3 east 5
banner 11,1,3 west 5
crate 14,2,3 east 1
banner 7,1,4 south 3
barrel 11,1,4 south 6
banner 5,2,4 south 4
armor 3,2,5 west 1
armor 5,2,7 south 1
banner 11,2,7 south 4
vine 4,1,8 south 4
vine 6,1,8 east 5
vine 9,1,8 north 2
vine 12,1,8 east 4
tree 12,2,8 south 4
armor 14,2,8 east 2
vine 6,1,9 east 3
banner 2,2,9 south 4
tree 7,2,9 west 7
bush 9,2,9 east 6
bush 12,2,9 north 5
banner 14,2,9 north 1
vine 6,1,10 west 1
tree 4,2,10 north 3
tree 7,2,10 south 7
bush 9,2,10 south 2
barrel 14,2,10 west 5
barrel 3,3,10 south 5
banner 13,3,10 west 3
banner 14,3,10 east 4
crate 5,3,11 south 1
barrel 6,3,11 north 3
crate 7,3,11 south 1
crate 8,3,11 north 1
barrel 9,3,11 south 4
crate 11,3,11 north 5
banner 13,3,11 south 5
tree 5,2,13 south 3
bush 7,2,13 west 2
tree 10,2,13 south 7
bush 6,2,14 north 4
sconce 4,1,1 west 6
sconce 6,1,1 north 6
lamp 12,1,2 up 4
sconce 14,1,2 south 4
lamp 4,1,3 up 6
sconce 10,2,3 west 5
drain 5,1,4 down 3
lamp 8,1,4 up 6
sconce 9,1,4 south 6
drain 11,1,4 down 5
sconce 12,1,4 east 5
lamp 4,2,4 up 4
drain 5,2,4 down 3
sconce 12,2,4 east 5
sconce 14,2,5 east 6
drain 3,2,6 down 2
sconce 6,2,6 north 2
sconce 10,2,6 north 5
sconce 11,2,6 west 1
lamp 3,2,7 up 4
outlet 9,2,7 north 2
sconce 2,1,8 north 4
lamp 3,1,8 up 4
sconce 10,1,8 south 4
lamp 12,1,8 up 5
sconce 3,3,8 east 3
outlet 13,3,8 west 5
lamp 5,1,9 up 5
lamp 9,1,9 up 4
lamp 12,1,9 up 6
lamp 3,2,9 up 4
lamp 13,2,9 up 6
lamp 3,3,9 up 1
drain 13,3,9 down 1
sconce 4,1,10 south 6
sconce 12,1,10 east 5
lamp 2,2,11 up 6
outlet 8,2,11 east 1
sconce 2,3,11 west 9
sconce 3,3,11 south 9
puddle 4,1,2 down 4
puddle 3,1,4 down 6
puddle 6,2,6 down 1
puddle 5,2,7 down 4
puddle 9,2,7 down 6
puddle 13,3,8 down 4
puddle 3,3,10 down 6
puddle 8,2,12 down 2
lamp 7,3,6 up 3
lamp 12,3,6 up 7

characters
robot 6,2,10
critter 8,2,9
explorer 2,2,8
robot 12,2,13
critter 5,3,11
explorer 14,3,11
robot 11,2,8
)";

// El hotel. Un perseguidor baja en el ascensor al coger la primera llave, y otro sale de la cocina al darle a la palanca de la suite, cuando hay que
// volver abajo. Los pasillos se vigilan solos: se va por las habitaciones, unidas por conductos en los que no caben.
const char* const kHotelDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# hunter 1: like guard 1, but when another one is after you, it cuts you off.
# pursuer 1: like guard 1, but slow, always near you, and nothing brings it down.
# levers: the keys that are levers: pulling one opens its door from afar.
# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.
# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# p two pistols, one in each hand, n a knife, to stab or to throw, g a double-barreled shotgun, r a precision rifle with a telescopic sight. The ammunition is for these too.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# After that, a guard who is not in every difficulty: from-normal, in normal and in nightmare; only-nightmare, just in that one.
# I invisibility and N night vision, for a while; M the map of the whole level.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# o two grenades: they bounce, and go off after two seconds or against someone. s two smoke bombs: nobody sees far through the smoke.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The hotel
tip: Room 207 is ready, but nobody has come out of it. If something heavy walks down the corridor, go through the rooms: they are joined by the service ducts.
seed: h80
gravity: yes
music: calm
clever: yes
levers: c
pursuer 1: random
hunter 2: route 6,3,6 12,3,6 10,3,9 4,3,9
pursuer 3: random from-normal

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |        E  |   |   |
+---+---+---+---+---+---+---+---+   +---+---+---+---+
|   |   |   |   |   |   |           |   |   |   |   |
+---+---+---+---+---+---+-C-+-=-+---+---+-=-+---+---+
|   |*          |   |        !      |    P   *  |   |
+---+   +   +   +---+   +   +   +   +   +---+   +---+
|   |   | 3     |   |               D           |   |
+---+   +   +   +---+   +   +   +   +   +   +   +---+
|   |           D   |               |           |   |
+---+---+-D-+---+   +-D-+---+-=-+-=-+---+-D-+---+---+
|   |           |  ^            & 1 |          ^|   |
+---+   +   +   +   +---+   +---+---+   +---+   +---+
|   |T          =                   D           |   |
+---+   +---+   +   +---+   +---+   +---+   +---+---+
|   |               |   |   |   |   |   |   |   |   |
+---+   +   +   +   +---+   +---+   +---+   +---+---+
|   |       |   |                   D           |   |
+---+   +   +   +   +   +   +   +   +   +---+   +---+
|   |           D                   |        a  |   |
+---+---+---+---+---+---+-D-+-=-+---+---+---+---+---+
|   |   |   |   |                   |   |   |   |   |
+---+---+---+---+   +   +   +   +   +---+---+---+---+
|   |   |   |   |        S          |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+-=-+---+---+-=-+---+---+
|   |                   |   |       |        b  |   |
+---+   +   +---+   +   +---+   +   +   +---+   +---+
|   |*      |   |   |               &           |   |
+---+   +   +---+   +   +---+   +   +   +   +   +---+
|   |       |   |       |   |       |           |   |
+---+---+-D-+---+-D-+---+---+-D-+---+---+-A-+---+---+
|   |                                          ^|   |
+---+---+---+---+   +---+-D-+---+   +---+---+---+---+
|   |           D   |           |   D        n  |   |
+---+   +---+   +   +   +---+   +   +   +   +   +---+
|   |N       s  |   |    *      D   |           |   |
+---+---+-D-+---+   +---+---+---+   +---+-D-+---+---+
|   |  ^                                        |   |
+---+---+---+   +---+   +---+   +---+   +---+---+---+
|   |   |   |    !      |   |    T      |   |   |   |
+---+---+---+---+-=-+---+---+---+-=-+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |c          |    I  |                    V  |   |
+---+   +   +   +   +   +   +   +   +---+   +   +---+
|   |                   =           |   |       |   |
+---+   +---+---+   +   +   +   +   +---+   +   +---+
|   |                   |                       |   |
+---+-&-+---+---+-B-+---+---+-=-+-D-+---+-=-+-D-+---+
|   |                 2                         |   |
+---+---+---+   +---+---+-D-+---+---+   +---+---+---+
|   |    *  |   |                   D   |    *  |   |
+---+   +   +   +   +   +---+---+   +   +---+   +---+
|   |       |   D    T              |   D       |   |
+---+---+-D-+   +---+---+---+---+---+   +---+---+---+
|   |                                           |   |
+---+---+---+---+---+   +---+   +---+---+---+---+---+
|   |   |   |   |   |        !  |   |   |   |   |   |
+---+---+---+---+---+---+-=-+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFF
FFFFFFFFFFFFF
FTTTTTTTTWWWF
FTTTTTTTTWWWF
FTTTTTTTTWWWF
FWWWWWWWMTTTF
FWWWWWWWWTTTF
FWWWWSWSWWMWF
FWWWWWWWWWWWF
FWWWWWWWWWWWF
FFFFFFFFFFFFF
FFFFFFFFFFFFF

walls 2
.............
.............
.WWMWWWWWWWW.
.WWWWWMWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.............
.............

walls 3
.............
.............
.WWWWWAAAAAA.
.WWWWWAAASAA.
.WWWWWAAAAAA.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.WWWWWWWWWWW.
.............
.............

lights 1
......xxxxx..
......xxxxx..
.~~~.----xxx.
.~~~.----xxx.
.~~~.----xxx.
.---.........
.---.........
.---......x..
.---.........
.---.........
....xxxxx....
....xxxxx....

lights 2
.............
.............
.xxx...--....
.xx...x--....
.xx....--....
.............
.....xxx.....
.....xxx.....
.~~~~~~~~~~~.
.~~~~~~~~~~~.
.............
.............

lights 3
.............
.............
.-----xxxxxx.
.-----xxxxxx.
.-----xxxxxx.
.xxxxxxxxxxx.
....-----.xx.
....-----.xx.
.............
.............
.............
.............

water 1
.............
.............
.............
......--.....
.............
.............
.............
.............
.............
.............
.............
.............

water 2
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

water 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 1
.............
.............
.............
.............
.............
.............
.............
..........n..
.............
.............
.............
.............

ceiling 2
.............
.............
...n.........
......n......
.............
.............
.............
.............
.............
.............
.............
.............

ceiling 3
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............

sounds
clock 7,1,9 10
dripping 7,1,4 10
wind 9,3,4 12
machine 11,1,7 7

signs
board 6,1,11 north Grand Hotel. Rooms available
plaque 6,1,7 south Reception to the right. Restaurant to the left. Swimming pool at the back
note 10,1,10 south Tonight: one guest, room 207. Do not call the lift for him. He takes it on his own
plaque 6,2,6 south Even numbers
plaque 10,2,6 north Room 207
note 3,2,4 east I hear him go by every few minutes. He is too big for the service ducts. He never runs, and he never gets tired
plaque 6,3,6 north Presidential suite. Key in 207
plaque 7,1,5 south Garden closed. Ask for it to be opened from the suite

triggers
take 12,1,10 open 8,1,6 east
take 12,1,10 appear 9,1,6
take 12,1,10 sound 9,1,6 bell
take 12,1,10 say The lift has come down. Nobody called it. Someone very heavy is getting out
take 12,2,3 open 9,2,4 east
take 12,2,3 light 8,2,6 failing
take 12,2,3 sound 9,2,4 machine
take 12,2,3 say The wardrobe has no back. There is a way to the room next door
take 2,3,3 open 2,3,5 south
take 2,3,3 appear 3,1,4
take 2,3,3 sound 5,3,4 thunder
take 2,3,3 say The garden is open, down there, behind the pool. The hotel does not want you to go

objects
bed 2,2,3 west 1
bed 6,2,3 east 2
bed 9,2,3 north 3
bed 10,2,3 north 2
bed 2,2,7 north 3
bed 6,2,7 west 1
bed 12,2,8 east 2
bed 4,3,3 north 3
bed 5,3,7 north 1
bed 8,3,8 south 2
bed 12,3,8 south 3
bed 2,3,8 west 2
mirror 5,2,4 west 1
mirror 4,3,4 south 2
mirror 9,1,5 east 1
shelf 12,1,9 east 1
shelf 2,1,5 south 2
crate 10,1,6 west 2
crate 12,1,5 east 3
plant 5,1,9 west 1
plant 9,1,10 east 2
vase 9,1,7 north 2
shelf 12,1,3 north 5
crate 3,2,3 north 1
shelf 5,2,3 north 3
crate 9,2,3 east 6
crate 12,2,3 east 4
mirror 3,3,3 north 1
shelf 4,3,3 east 2
crate 8,3,3 north 2
barrel 10,3,3 north 1
barrel 11,3,3 north 6
vase 6,1,4 west 5
crate 12,1,4 east 5
shelf 2,2,4 west 5
shelf 6,2,4 west 1
crate 11,2,4 north 2
picture 12,2,4 east 7
crate 2,3,4 west 1
shelf 3,3,4 south 2
barrel 11,3,4 west 4
crate 12,3,4 east 2
vase 4,1,5 south 2
shelf 10,1,5 west 4
picture 9,2,5 east 1
crate 2,3,5 west 6
shelf 6,3,5 east 2
picture 5,1,6 west 3
shelf 6,1,6 south 4
picture 7,1,6 north 2
plant 12,1,6 north 2
shelf 11,2,6 south 6
shelf 9,3,6 south 4
shelf 10,3,6 north 4
crate 3,1,7 south 6
picture 8,1,7 south 8
picture 11,1,7 north 15
vase 12,1,7 south 6
crate 3,2,7 south 1
shelf 5,2,7 east 6
crate 6,2,7 north 6
shelf 11,2,7 north 3
crate 12,2,7 east 2
shelf 2,3,7 west 3
mirror 8,3,7 north 1
mirror 9,3,7 north 3
shelf 12,3,7 north 5
crate 3,1,8 north 1
picture 9,1,8 west 9
shelf 7,2,8 north 6
crate 8,2,8 south 1
picture 9,2,8 east 11
picture 10,2,8 south 10
shelf 4,3,8 west 4
shelf 6,3,8 south 1
shelf 8,3,8 north 6
picture 10,3,8 west 16
picture 3,1,9 east 20
shelf 8,1,9 north 3
shelf 11,1,9 south 6
shelf 3,2,9 south 1
crate 4,2,9 north 1
picture 8,2,9 north 23
crate 3,3,9 south 3
shelf 7,3,9 north 2
crate 8,3,9 north 2
shelf 9,3,9 north 5
mirror 10,3,9 south 1
shelf 12,3,9 east 3
crate 4,1,10 south 5
mirror 5,1,10 south 5
mirror 6,1,10 south 5
crate 11,1,10 south 6
mirror 6,3,10 south 2
tree 6,1,12 south 2
bush 8,1,12 south 4
drain 6,1,3 down 6
sconce 10,1,3 north 5
lamp 2,2,3 up 6
lamp 5,2,3 up 3
lamp 6,2,3 up 8
lamp 5,3,3 up 6
outlet 2,1,4 west 5
sconce 3,1,4 west 5
lamp 4,1,4 up 3
lamp 11,1,4 up 6
lamp 9,2,4 up 5
sconce 2,1,5 west 1
lamp 10,1,5 up 6
sconce 2,2,5 west 6
lamp 5,2,5 up 3
lamp 2,3,5 up 5
lamp 3,3,5 up 6
lamp 4,3,5 up 5
lamp 6,3,5 up 5
lamp 3,1,6 up 6
lamp 10,1,6 up 3
lamp 9,2,6 up 6
lamp 10,2,6 up 3
lamp 11,2,6 up 1
sconce 12,2,6 north 5
lamp 2,3,6 up 6
lamp 2,1,7 up 6
sconce 10,1,7 south 2
sconce 3,2,7 north 3
sconce 7,2,7 south 5
lamp 8,2,7 up 6
sconce 12,2,7 north 1
lamp 7,2,8 up 5
lamp 8,2,8 up 6
lamp 9,3,8 up 6
lamp 11,3,8 up 5
sconce 4,1,9 west 6
lamp 7,1,9 up 1
lamp 10,1,9 up 9
sconce 12,1,9 north 4
lamp 3,2,9 up 1
lamp 8,2,9 up 2
lamp 10,2,9 up 1
sconce 11,2,9 south 1
lamp 4,3,9 up 8
lamp 10,1,10 up 2
sconce 11,1,10 north 9
puddle 4,1,3 down 2
puddle 2,1,4 down 6
puddle 12,3,5 down 1

characters
critter 11,1,10
explorer 9,1,2
robot 2,2,6
critter 10,3,7
explorer 10,1,10
robot 9,2,5
critter 11,3,5
explorer 11,2,7
)";

// La comisaría. Al coger la llave del despacho se abre el calabozo del perseguidor, al que nada hace caer. Los pasillos dan la vuelta en las dos
// plantas, y hay dos conductos por los que no cabe; el de la sala de pruebas se abre al coger la otra llave, para no salir por donde él entra.
const char* const kPoliceDrawing = R"(mesh-maze 1
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.
# ? a secret door: it looks like a wall until someone pushes it.
# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.
# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.
# pursuer 1: like guard 1, but slow, always near you, and nothing brings it down.
# P a pistol, G a shotgun, ! a box of ammunition for both.
# clever: with 'yes', the guards call each other and look for you when they lose you.
# I invisibility and N night vision, for a while; M the map of the whole level.
# K a medikit, H an extra heart, V an armor that takes one hit.
# T two bottles to throw: the guards go to see what broke.
# o two grenades: they bounce, and go off after two seconds or against someone. s two smoke bombs: nobody sees far through the smoke.
# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.
# lights: . lit, - dim, x dark.
# lights: also ~ flickering: the lamps go out every few seconds, all at once.
# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.
# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.
# also mirror, and puddle (its wall is down).
# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.
# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).
# characters: explorer, robot or critter; and its cell (column, floor, row).
# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).
# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.
# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.
# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.
# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.
# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.
name: The police station
tip: Somebody bent the bars of cell two, from the inside. It walks slowly, but nothing stops it. It does not fit through the ducts.
seed: h79
gravity: yes
music: doom
clever: yes
guard 1: route 10,2,4 4,2,4 4,2,8 10,2,8
pursuer 2: random

floor 1
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |E          |   |
+---+---+---+---+---+---+---+---+---+---+---+   +---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+-D-+---+
|   |  ^        |   |   |   |!                  |   |
+---+---+---+   +---+---+---+---+---+-B-+---+---+---+
|   |*      =                           =a      |   |
+---+   +   +   +---+---+-=-+---+---+   +   +   +---+
|   |           |                   |   D       |   |
+---+---+---+   +   +---+   +---+   +   +   +   +---+
|   | 2     &   D   |   |   |   |   D   |       |   |
+---+---+---+   +   +---+   +---+   +   +---+   +---+
|   |           |        T       *  |   |   |   |   |
+---+   +   +   +---+-=-+---+-=-+---+   +---+   +---+
|   |    !  =                           D       |   |
+---+---+---+-D-+---+---+   +---+---+-D-+---+---+---+
|   |            T  =                        s  |   |
+---+   +   +   +   +   +   +   +   +   +   +   +---+
|   |P      |       D           |           |  ^|   |
+---+---+---+---+---+---+-D-+-=-+---+---+---+---+---+
|   |   |   |   |                   |   |   |   |   |
+---+---+---+---+   +   +   +   +   +---+---+---+---+
|   |   |   |   |        S          |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+-=-+---+-=-+---+---+
|   |   |   |I              ?            *  |   |   |
+---+   +---+---+-D-+---+---+---+---+-D-+---+---+---+
|   |                                           |   |
+---+   +---+   +---+---+-=-+---+---+   +---+   +---+
|   |   |   |   |   |    b          =   |   |   |   |
+---+   +---+   +---+   +   +---+   +   +---+   +---+
|   |   |   |       &       |   |   A   |   |   |   |
+---+   +---+   +---+   +   +---+   +   +---+   +---+
|   |   |   |   |   |    V          | 1 |   |   |   |
+---+   +---+   +---+---+-=-+---+-=-+   +---+   +---+
|   |                                           |   |
+---+---+-D-+-=-+---+-D-+---+-D-+---+-=-+---+   +---+
|   |                   |                   D   |   |
+---+   +   +---+---+   +   +   +---+   +   +   +---+
|   |*               !  |        *  |    s  |   |   |
+---+---+---+---+-=-+---+---+-=-+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+
|   |   |   |   |   |   |   |   |   |   |   |   |   |
+---+---+---+---+---+---+---+---+---+---+---+---+---+

walls 1
FFFFFFFFFFFFF
FFFFFFFFFFFFF
FBBBBBBMMMMMF
FSSBBBBBBBWWF
FSSBWWWWWBWWF
FSSBWWWWWBWWF
FSSBWWWWWBBMF
FSSBBBBBBBBBF
FMMMMBBBBBBBF
FMMMMBBBBBBBF
FFFFFFFFFFFFF
FFFFFFFFFFFFF

walls 2
.............
.............
.TTWWWWWWWWT.
.TTTTTTTTTTT.
.TTTTMMMMTTT.
.TTTMMMMMTTT.
.TTTTMMMMTTT.
.TTTTTTTTTTT.
.SSSSSWWWWWT.
.SSSSSWWWWWT.
.............
.............

lights 1
.........xxx.
...........x.
...~...xxxx..
.--~.........
.--~xxxxx....
.--~xxxxx....
.--~xxxxx..x.
.--~.........
.----........
.----........
....xxxxx....
....xxxxx....

lights 2
.............
.............
.............
.........~...
.....----~...
....x----~...
.....----~...
.........~...
.xxxxx.......
.xxxxx.......
.............
.............

ceiling 1
.............
.............
.............
.............
.............
.............
...........n.
.............
.............
.............
.............
.............

ceiling 2
.............
.............
.............
.............
.............
....n........
.............
.............
.............
.............
.............
.............

sounds
clock 7,1,9 10
dripping 3,1,8 8
rain 7,1,12 10

signs
board 6,1,11 north Police station. Open all night
plaque 7,1,8 north Cells to the left. Chief's office to the right
plaque 4,1,5 east Records. Lights off when you leave
note 3,1,7 north Cell two: do not open. It does not sleep, it does not sit down, and it has not stopped walking since Tuesday
note 4,1,10 south Eight bullets, and it did not even look at me. It is slow: walk away. Go round, break a bottle, use the ducts
plaque 10,2,7 west Evidence. The key is in the chief's office
plaque 9,1,4 north Garage

triggers
take 11,1,4 open 3,1,6 east
take 11,1,4 appear 2,1,6
take 11,1,4 light 7,1,8 failing
take 11,1,4 sound 4,1,6 bell
take 11,1,4 say Cell two is open. Whatever was inside is walking, without any hurry, towards you
take 7,2,5 open 5,2,6 east
take 7,2,5 sound 6,2,6 machine
take 7,2,5 say The grille of the duct comes off. It is narrow: you fit, and it doesn't

objects
bed 2,1,5 west 1
bed 2,1,7 west 2
shelf 5,1,5 north 1
shelf 6,1,5 north 2
shelf 8,1,5 north 3
shelf 5,1,7 south 2
shelf 7,1,7 south 3
shelf 9,1,7 south 1
shelf 6,2,5 north 2
shelf 8,2,7 south 1
crate 6,2,7 south 2
bed 7,2,10 south 2
bed 7,2,9 north 3
crate 10,1,3 north 3
crate 11,1,3 north 2
barrel 4,2,10 south 1
mirror 11,1,8 south 1
tree 12,1,1 east 4
barrel 3,1,3 south 3
crate 8,1,3 north 3
shelf 4,2,3 west 3
shelf 8,2,3 north 1
mirror 11,2,3 east 6
crate 6,1,4 south 3
plant 4,2,4 north 3
plant 6,2,4 north 6
mirror 7,2,4 north 6
plant 8,2,4 north 6
shelf 5,1,5 west 3
picture 10,1,5 west 3
crate 8,2,5 north 5
picture 5,1,6 east 5
shelf 9,1,6 west 6
mirror 10,1,6 east 3
vase 4,2,6 west 5
barrel 7,2,6 east 3
vase 10,2,6 east 2
mirror 12,2,6 east 3
barrel 3,1,8 south 3
picture 12,1,8 east 4
plant 6,2,8 north 3
vase 11,2,8 south 2
crate 3,1,9 north 3
barrel 9,1,9 north 3
mirror 12,1,9 north 3
vine 6,2,9 east 5
shelf 11,2,9 north 5
barrel 2,1,10 west 2
barrel 3,1,10 south 4
crate 4,1,10 west 6
crate 5,1,10 south 1
barrel 6,1,10 south 3
crate 10,1,10 south 2
barrel 2,2,10 west 1
vine 3,2,10 south 3
shelf 9,2,10 east 1
tree 5,1,12 west 2
tree 6,1,12 south 5
tree 8,1,12 south 6
sconce 3,1,3 north 8
drain 4,1,3 down 6
lamp 8,1,3 up 6
sconce 12,1,3 east 9
lamp 2,2,3 up 9
sconce 4,2,3 north 1
sconce 7,2,3 south 3
lamp 2,1,4 up 6
lamp 12,1,4 up 3
lamp 5,2,4 up 2
lamp 7,2,4 up 1
lamp 8,2,4 up 4
sconce 9,2,4 south 3
drain 12,2,4 down 1
lamp 2,1,5 up 4
lamp 4,1,5 up 4
sconce 12,1,5 east 5
lamp 4,2,5 up 7
lamp 8,2,5 up 5
lamp 12,2,5 up 2
sconce 2,1,6 west 6
sconce 3,1,6 north 5
sconce 7,1,6 west 5
lamp 11,1,6 up 1
drain 2,1,7 down 6
drain 3,1,7 down 6
sconce 4,1,7 east 3
outlet 4,2,7 west 1
drain 7,2,7 down 3
lamp 9,2,7 up 5
drain 12,2,7 down 6
lamp 3,1,8 up 6
lamp 4,1,8 up 1
sconce 5,1,8 north 1
lamp 9,1,8 up 1
sconce 2,2,8 west 9
drain 5,2,8 down 2
outlet 7,2,8 south 2
drain 9,2,8 down 3
sconce 11,2,8 north 7
outlet 5,1,9 north 3
lamp 6,1,9 up 2
lamp 7,1,9 up 1
lamp 8,1,9 up 3
sconce 11,1,9 north 2
drain 6,2,9 down 3
lamp 12,2,9 up 4
sconce 2,1,10 south 5
lamp 3,1,10 up 6
drain 9,1,10 down 4
drain 3,2,10 down 2
sconce 4,2,10 north 6
sconce 6,2,10 south 6
lamp 8,2,10 up 2
lamp 10,2,10 up 3
sconce 11,2,10 south 2
sconce 12,2,10 south 1
puddle 8,1,3 down 6
puddle 3,1,4 down 5
puddle 4,2,5 down 5
puddle 9,2,6 down 5
puddle 10,1,8 down 1
puddle 5,1,9 down 4
puddle 5,2,9 down 2

characters
critter 9,2,8
explorer 11,2,4
robot 3,2,8
critter 4,1,9
explorer 8,2,5
)";

} // namespace meshmaze
