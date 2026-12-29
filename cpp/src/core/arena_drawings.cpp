// Las arenas hechas a mano (arena.h), dibujadas en el formato de los ficheros de nivel (blueprint_text.h). Ninguna tiene callejones sin salida.
// El inicio y la salida no se usan, pero todos los planos los llevan.
#include "core/arena_drawings.h"

namespace meshmaze {

// El anillo. Un pasillo da la vuelta a todo, y en medio está la plaza del lanzacohetes: cuatro puertas y dos esquinas abiertas.
const char* const kRingDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+-=-+---+---+---+---+-=-+
=S   o       V       p      |
+   +   +---+   +---+   +   +
|O   Z      :   |   |G   K  |
+   +---+   +-D-+---+---+   +
|   |   |    r   O  |   |   |
+   +---+   +   +   +---+   +
|!      D    J      D    !  |
+   +---+   +   +   +---+   +
|   |   |O          |   |n  |
+   +---+---+-D-+   +---+   +
|K   G  |   |   :    X   O  |
+   +   +---+   +---+   +   +
|    g       !   W   s   E  =
+-=-+---+---+---+---+-=-+---+

walls 1
SSSSSSS
SMMSSMS
SSBBBSS
SSBBBSS
SSBBBSS
SMSSMMS
SSSSSSS
)";

// La azotea. Abajo, pasillos y dos salas; arriba, un sitio abierto con ventanas a todos lados. Se sube por dos escaleras y dos ascensores.
const char* const kRooftopDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+-=-+---+---+---+
|S   o       K   p     ^|
+   +---+   +---+---+   +
|        O  |   |   |   |
+   +   +   +---+---+   +
|!  |Z             L    =
+   +---+   +   +---+   +
=      L    |    G  |!  |
+   +---+---+   +   +   +
|g  |   |   |O          |
+   +---+---+   +---+   +
|  ^     K              |
+---+---+---+-=-+---+---+

floor 2
+---+-:-+---+-:-+---+---+
|X       n              |
+   +---+---+   +---+   +
|   |O       r   G  |K  :
+   +   +   +   +   +   +
:           |H      |   |
+   +   +---+   +   +   +
|   |    J      |       :
+   +   +   +---+   +   +
:V  |!              |O  |
+   +---+   +---+---+   +
|    s       !       E  |
+---+---+-:-+---+-:-+---+

walls 1
BBBBBB
BWWBBB
BWWBBB
BBBTTB
BBBTTB
BBBBBB

walls 2
SSSSSS
SMMMMS
SMMMMS
SMMMMS
SMMMMS
SSSSSS
)";

// Los baños. En medio, una piscina: se anda despacio, y el fondo es tóxico. Ahí están el lanzacohetes y el corazón. Dos esquinas se comunican.
const char* const kBathsDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+---+-=-+---+---+---+---+---+
|S   O   !       U       W   x  |
+   +---+---+   +---+---+   +   +
|   |   |n   o   r   p  |G  |K  |
+   +---+   +   +   +   +   +   +
|G      D    J          =    !  |
+   +---+   +   +   +   +---+   +
=       =        H      D    X  |
+   +   +   +   +   +   +---+   +
|K  |Z  |    g       s  |   |   =
+   +   +---+---+   +---+---+   +
|x   W       V       !   O   E  |
+---+---+---+---+---+-=-+---+---+

walls 1
BTTTTTTB
BTTTTTWB
BTTTTTWB
BWTTTTTB
BWTTTTTB
BTTTTTTB

water 1
........
..----..
..-xx-..
..-xx-..
..----..
........
)";

// La fundición. La nave cruza de lado a lado, y para llegar al lanzacohetes hay que pasar por debajo de una prensa. Por arriba va una pasarela.
const char* const kFoundryDrawing = R"(mesh-maze 1
gravity: yes

floor 1
+---+-=-+---+---+---+---+---+
|S   p   o     L     !   K  |
+   +---+   +---+   +---+   +
|   |   |   |   |O  |   |  ^|
+   +---+   +---+   +---+   +
|!   O       J       O   g  |
+   +---+   +---+   +---+   +
|  ^|   |O  |   |   |   |G  |
+   +---+   +---+   +---+   +
|    K         L     O      |
+---+---+---+---+-=-+---+---+

floor 2
+---+---+-=-+---+---+---+---+
|V   G               K      |
+   +---+---+   +---+---+   +
|   |   |   |n  |   |   |   |
+   +---+---+   +---+---+   +
|Z       r   Q           !  |
+   +---+---+   +---+---+   +
|   |   |   |   |   |   |   =
+   +---+---+   +---+---+   +
|    !   s           X   E  |
+-^-+---+---+---+-=-+---+---+

walls 1
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM
MMMMMMM

walls 2
BBBMBBB
BBBMBBB
BMMMMMB
BBBMBBB
BBBMBBB

lights 1
.......
.......
.-----.
.......
.......

lights 2
.......
.......
.......
.......
.......

ground 1
.......
..~....
.......
....~..
.......

ground 2
.......
.......
.......
.......
.......

ceiling 1
.......
.......
..v.v..
.......
.......

ceiling 2
.......
.......
.......
.......
.......
)";

// En órbita. Sin peso: las aristas de un cubo y, dentro, el núcleo, con un paso en cada cara. Los tiros llegan de las seis direcciones.
const char* const kOrbitDrawing = R"(mesh-maze 1
gravity: no

floor 1
+---+-=-+---+---+
|S ^ p   K   Z ^|
+   +   +---+   +
:s  |  ^|   |O  |
+   +---+---+   +
|   |   |   |   |
+   +---+---+   +
|G ^ !       X ^|
+---+---+-:-+---+

floor 2
+---+---+---+---+
|  ^|   |o     ^=
+---+-=-+   +---+
|   |J ^ O ^|   |
+---+   +   +---+
|n     ^   ^|   |
+   +---+---+---+
|K ^|   |   |! ^|
+---+---+---+---+

floor 3
+---+---+---+---+
|! ^|   |   |V ^|
+---+---+---+   +
|   |    r      |
+---+   +   +---+
|   |O   Q ^|   |
+---+   +-=-+---+
=  ^    |   |  ^|
+---+---+---+---+

floor 4
+---+---+-=-+---+
|!   K       G  |
+   +---+---+   +
|   |   |   |g  :
+   +---+---+   +
|O  |   |   |   |
+   +---+   +   +
|Z           E  |
+---+-:-+---+---+

walls 1
MMMM
MMMM
MMMM
MMMM

walls 2
MMMM
MTTM
MTTM
MMMM

walls 3
MMMM
MTTM
MTTM
MMMM

walls 4
MMMM
MMMM
MMMM
MMMM
)";

} // namespace meshmaze
