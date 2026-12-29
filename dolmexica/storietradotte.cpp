#include "storietradotte.h"

#include <algorithm>
#include <vector>

#include "../prism/gl/font_gl.h"
#include <prism/mugenspritefilereader.h>

#include "lingua.h"
#include "finali.h"

using namespace std;
using namespace prism;

// Sfondi che non sono un colore solo
#define TRASPARENTE 0u
#define SFUMATO 1u			// si toglie solo l'inchiostro blu, lasciando la sfumatura grigia

struct Stile {
	uint32_t mFondo, mInchiostro;
	int mAltezza;			// del carattere, in punti dell'immagine; si rimpicciolisce da solo se la frase non ci sta
	int mLato;				// -1 sinistra, 0 centro, 1 destra
	bool mGrassetto;
};

static const Stile CREMA = { 0xFFE2E2C2, 0xFF202030, 13, 0, false };
static const Stile CARTA = { 0xFFFCFCF0, 0xFF101010, 13, 0, false };
static const Stile BIANCO = { 0xFFFFFFFF, 0xFF101010, 13, 0, false };
static const Stile TITOLO = { 0xFF0080C0, 0xFF000050, 20, 0, true };
static const Stile AZZURRO = { 0xFF047ABC, 0xFF081018, 16, 0, true };
static const Stile MARE = { 0xFF0080C0, 0xFF000008, 14, 0, true };
static const Stile FINE = { 0xFF000000, 0xFFFFFFFF, 26, 0, true };
static const Stile FINE_AUTORE = { 0xFF000000, 0xFF9098A8, 12, 0, false };
static const Stile SOTTOTITOLO = { 0xFF0C1222, 0xFFFFFFFF, 13, 0, false };
static const Stile SCHEDA = { TRASPARENTE, 0xFFFFFF00, 12, -1, true };
static const Stile CARTELLO = { SFUMATO, 0xFF182070, 12, -1, false };
static const Stile CARTELLO_NOME = { SFUMATO, 0xFF182070, 15, 1, true };
static const Stile MOSSA = { TRASPARENTE, 0xFFC6D3DE, 10, -1, true };
static const Stile MOSSA_DIFESA = { TRASPARENTE, 0xFF6B7D84, 10, -1, true };
static const Stile MOSSA_SUPER = { TRASPARENTE, 0xFFFF9A00, 10, -1, true };
static const Stile MOSSA_FINALE = { TRASPARENTE, 0xFFFF2000, 10, -1, true };

struct Frase {
	const char* mFile;				// ultima cartella e file delle immagini, in minuscolo
	int mGruppo, mPrima, mUltima;	// immagini che portano la frase
	int mX0, mY0, mX1, mY1;			// riquadro da ripulire, estremi compresi
	const Stile& mStile;
	const char* mTesti[3];			// italiano, inglese, spagnolo; vuoto = l'immagine va gia' bene cosi'
};

static const Frase FRASI[] = {
	{ "shiryu/shiryuintro.sff", 19, 0, 0, 7, 7, 250, 42, CREMA, { "Sirio, il tuo addestramento è quasi\nfinito: ora te ne andrai, vero?", "Shiryu, your training is almost over.\nYou will be leaving now, won't you?", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 1, 1, 7, 7, 250, 42, CREMA, { "Sì, Fiore di Luna, mi dispiace: ho promesso di\ntornare in Giappone con l'armatura del Dragone", "Yes, Shunrei, I'm sorry, but I promised to\nreturn to Japan with the Dragon Cloth", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 2, 2, 7, 7, 250, 42, CREMA, { "È in pensiero per te, Sirio,\nti vuole molto bene", "She worries about you, Shiryu,\nshe loves you very much", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 3, 3, 7, 7, 250, 42, CREMA, { "Sei riuscito a invertire il corso\ndella cascata", "You have reversed the flow\nof the waterfall", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 4, 4, 7, 7, 250, 42, CREMA, { "Hai conquistato l'armatura del Dragone,\nora sei degno di indossarla", "You have earned the Dragon Cloth,\nnow you are worthy of wearing it", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 5, 5, 7, 7, 250, 42, CREMA, { "Hai combattuto bene, caro Sirio, ma\nti aspettano battaglie ancora più dure", "You fought well, dear Shiryu, but\neven harder battles await you", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 6, 6, 7, 7, 250, 42, CREMA, { "Sei valoroso e leale, ma non fidarti troppo:\ndevi essere sempre pronto", "You are brave and loyal, but don't be\noverconfident: always be ready", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 7, 7, 7, 7, 250, 42, CREMA, { "Questa ti aiuterà, Sirio:\nL'ARMATURA D'ORO DI LIBRA!!!", "This will help you, Shiryu:\nTHE LIBRA GOLD CLOTH!!!", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 8, 8, 7, 7, 250, 42, CREMA, { "Grazie, Vecchio Maestro, per la fiducia\ne per avermi reso degno di questa armatura", "Thank you, Old Master, for your trust and for\nmaking me worthy of this Cloth", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 9, 9, 7, 7, 250, 42, CREMA, { "Con essa proteggerò ATENA", "With it I will protect ATHENA", nullptr } },
	{ "shiryu/shiryuintro.sff", 19, 10, 10, 7, 7, 250, 42, CREMA, { "SONO SIRIO, CAVALIERE DEL DRAGONE,\nPROTETTORE DI ATENA!!!", "I AM SHIRYU, THE DRAGON SAINT,\nPROTECTOR OF ATHENA!!!", nullptr } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 0, 0, 7, 7, 250, 42, CREMA, { "Mamma, dammi la forza di\nsconfiggere tutti i miei nemici", "Mother, give me the strength\nto defeat all my enemies", "Mamá, dame la fuerza para\nvencer a todos mis enemigos" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 1, 1, 7, 7, 250, 42, CREMA, { "Devo riportare in Giappone\nl'armatura del Cigno", "I must bring the Cygnus Cloth\nback to Japan", "Debo llevar a Japón\nla armadura del Cisne" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 2, 2, 7, 7, 250, 42, CREMA, { "Cigno Nero", "Black Swan", "Cisne Negro" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 3, 3, 7, 7, 250, 42, CREMA, { "Il mio maestro,\nil Maestro dei Ghiacci", "My master,\nthe Crystal Saint", "Mi maestro,\nel Caballero de Cristal" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 4, 4, 7, 7, 250, 42, CREMA, { "Scorpio,\ncavaliere d'oro dello Scorpione", "Milo,\nthe Scorpio Gold Saint", "Milo,\ncaballero de oro de Escorpio" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 5, 5, 7, 7, 250, 42, CREMA, { "Acquarius,\ncavaliere d'oro dell'Acquario", "Camus,\nthe Aquarius Gold Saint", "Camus,\ncaballero de oro de Acuario" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 6, 6, 7, 7, 250, 42, CREMA, { "Siete stati avversari valorosi", "You have been worthy opponents", "Habéis sido rivales valerosos" } },
	{ "hyoga del cisne ii/hyogaintro.sff", 11, 7, 7, 7, 7, 250, 42, CREMA, { "Grazie a tutti voi ho potuto\nraggiungere il settimo senso", "Thanks to all of you I was able\nto reach the Seventh Sense", "Gracias a todos vosotros pude\nalcanzar el Séptimo Sentido" } },
	{ "seiya/seiyaintro.sff", 30, 0, 0, 7, 7, 250, 42, CREMA, { "Castalia: il Grande Sacerdote\nti ha scelto per indossare...", "Marin: the Grand Pope\nhas chosen you to wear...", "Marin: el Gran Patriarca\nte ha elegido para llevar..." } },
	{ "seiya/seiyaintro.sff", 30, 1, 1, 7, 7, 250, 42, CREMA, { "...l'armatura di Pegasus.\nMostrati degno di indossarla.", "...the Pegasus Cloth.\nProve yourself worthy of it.", "...la armadura de Pegaso.\nMuéstrate digno de ella." } },
	{ "seiya/seiyaintro.sff", 30, 2, 2, 7, 7, 250, 42, CREMA, { "FULMINE DI PEGASUS!", "PEGASUS METEOR FIST!", "¡METEOROS DE PEGASO!" } },
	{ "seiya/seiyaintro.sff", 30, 3, 3, 7, 7, 250, 42, CREMA, { "Atena, prometto di proteggerti\nanche a costo della vita", "Athena, I promise to protect you\neven at the cost of my life", "Atenea, prometo protegerte\naunque me cueste la vida" } },
	{ "seiya/seiyaintro.sff", 30, 4, 4, 7, 7, 250, 42, CREMA, { "Grazie, Micene: la tua armatura mi ha\naiutato a battere i nemici di Atena", "Thank you, Aiolos: your Cloth helped\nme defeat the enemies of Athena", "Gracias, Aioros: tu armadura me ayudó\na vencer a los enemigos de Atenea" } },
	{ "seiya/seiyaintro.sff", 30, 5, 5, 7, 7, 250, 42, CREMA, { "Con l'armatura d'oro del Sagittario\nnon temiamo più nessun nemico", "With the Sagittarius Gold Cloth\nwe no longer fear any enemy", "Con la armadura de oro de Sagitario\nya no tememos a ningún enemigo" } },
	{ "cid de mizar zeta/cydintro.sff", 5, 11, 11, 41, 8, 251, 41, CARTA, { "Andromeda, finiamo la battaglia\niniziata in Oriente. Ricordi?", "Andromeda, let's finish the fight\nwe had in the East. Remember?", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 12, 12, 6, 8, 211, 41, CARTA, { "Sì, ricordo benissimo. Quel giorno\nhai tentato di uccidere Atena! Ma...", "Oh yes, I remember well. That day\nyou tried to kill Athena! But...", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 13, 13, 6, 8, 211, 41, CARTA, { "...ti ho fermato con il potere\ndella catena di Andromeda.", "...I stopped you with the power\nof the Andromeda Chain.", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 14, 14, 41, 8, 251, 41, CARTA, { "È vero, ma non accadrà più. Ti\ndistruggerò con gli Artigli della Tigre!", "True, but never again. I will destroy\nyou with the Viking Tiger Claw!", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 15, 15, 6, 8, 211, 41, CARTA, { "Vedremo! La catena di Andromeda\nmi proteggerà dal tuo attacco.", "We'll see! The Andromeda Chain\nwill protect me from your attack.", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 16, 16, 41, 8, 251, 41, CARTA, { "La difesa della tua catena è come\nun muro, ma ha un'apertura.", "Your chain's defence is like a wall,\nbut it has an opening.", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 17, 17, 6, 8, 211, 41, CARTA, { "Maledizione, è vero. Ma userò\nla Tempesta della Nebulosa!", "Damn, it's true. But I will use\nthe power of the Nebula Storm!", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 18, 18, 41, 8, 251, 41, CARTA, { "Non puoi vincere, Andromeda! Atena\nmorirà e voi non potrete farci nulla, ah ah", "You can't beat me, Andromeda! Athena\nwill die and you can do nothing, ha ha", nullptr } },
	{ "cid de mizar zeta/cydintro.sff", 5, 19, 19, 6, 8, 211, 41, CARTA, { "Cosmo, raggiungi il settimo senso! Mizar,\nsarai sconfitto: mi serve il tuo zaffiro.", "Cosmo, reach the seventh sense! Syd,\nyou will fall: I need your Odin Sapphire.", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 11, 11, 39, 8, 251, 41, CARTA, { "Ah, ah... Ho servito il mio amato\npaese, Asgard, con la vita, ah ah...", "Ah, ah... I have served my beloved\nland of Asgard with my life, ah ah...", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 12, 12, 6, 8, 211, 41, CARTA, { "Ce l'ho fatta, ho sconfitto Mizar...", "I did it, I have defeated Syd...", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 13, 13, 6, 8, 211, 41, CARTA, { "La Tempesta della Nebulosa ha\nvinto l'Impulso Azzurro...", "The Nebula Storm overcame\nthe Blue Impulse...", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 14, 14, 6, 8, 211, 41, CARTA, { "Ho un altro zaffiro di Odino. Ne\nmanca solo uno, quello di Orion...", "I have another Odin Sapphire. Only\none is missing: Siegfried's...", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 15, 15, 6, 8, 211, 41, CARTA, { "Salveremo Atena e spezzeremo\nl'incantesimo dell'anello del Nibelungo.", "We will save Athena and break\nthe spell of the Nibelung Ring.", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 16, 16, 6, 8, 211, 41, CARTA, { "Mizar era un avversario potente.\nNon lo dimenticherò mai.", "Syd was a powerful opponent.\nI will never forget him.", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 17, 17, 6, 8, 211, 41, CARTA, { "Che cos'è questo...?", "What is this...?", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 18, 18, 6, 8, 211, 41, CARTA, { "Sento un cosmo potente...", "I sense a powerful cosmo...", nullptr } },
	{ "cid de mizar zeta/cydending.sff", 5, 19, 19, 41, 8, 251, 41, CARTA, { "Ora io, Alcor, sarò il Cavaliere\ndi Asgard della stella Zeta! Ah ah ah", "Now I, Bud of Alcor, will be the\nGod Warrior of Zeta! Ha ha ha", nullptr } },
	{ "isaac de kraken/isaakintro.sff", 5, 11, 11, 48, 8, 251, 41, BIANCO, { "Sei tu, Abadir, amico mio?\nCredevo che fossi morto!", "Is it you, Isaac, my friend?\nI thought you were dead!", "¿Eres tú, Isaac, amigo mío?\n¡Creía que habías muerto!" } },
	{ "isaac de kraken/isaakintro.sff", 5, 12, 12, 8, 8, 212, 41, BIANCO, { "No, purtroppo per te. Io, Abadir\ndel Kraken, Generale degli abissi...", "No, unluckily for you. I, Isaac\nof the Kraken, General of the seas...", "No, por desgracia para ti. Yo, Isaac\nde Kraken, General de los mares..." } },
	{ "isaac de kraken/isaakintro.sff", 5, 13, 13, 8, 8, 212, 41, BIANCO, { "...giuro che ti ucciderò, ma prima ti\nprenderò un occhio: per colpa tua...", "...swear I will kill you, but first I will\ntake your eye, because it's your fault...", "...juro que te mataré, pero antes te\nquitaré un ojo, pues por tu culpa..." } },
	{ "isaac de kraken/isaakintro.sff", 5, 14, 14, 8, 8, 212, 41, BIANCO, { "...ho perso il mio per salvarti la vita.\nSei un debole.", "...I lost mine saving your life.\nYou are weak.", "...perdí el mío al salvarte la vida.\nEres débil." } },
	{ "isaac de kraken/isaakintro.sff", 5, 15, 15, 48, 8, 251, 41, BIANCO, { "Se ci tieni, prendi il mio occhio,\nma lasciami salvare la dea Atena.", "If you want it, take my eye, but\nlet me save the goddess Athena.", "Si tanto lo quieres, toma mi ojo, pero\ndéjame salvar a la diosa Atenea." } },
	{ "isaac de kraken/isaakintro.sff", 5, 16, 16, 8, 8, 212, 41, BIANCO, { "No! Non riuscirai mai a spezzare la mia\ncolonna, morirai qui per mano di...", "No! You will never break my pillar,\nyou will die here at the hands of...", "¡No! Nunca romperás mi pilar,\nmorirás aquí a manos de..." } },
	{ "isaac de kraken/isaakintro.sff", 5, 17, 17, 8, 8, 212, 41, BIANCO, { "...chi ti ha salvato la vita.\nNon è ironico?", "...the one who saved your life.\nIsn't it ironic?", "...quien te salvó la vida.\n¿No es irónico?" } },
	{ "isaac de kraken/isaakintro.sff", 5, 18, 18, 48, 8, 251, 41, BIANCO, { "Ti supplico, Abadir, lasciami passare:\nnon posso combattere contro di te.", "I beg you, Isaac, let me pass,\nI cannot fight you.", "Te lo ruego, Isaac, déjame pasar,\nno puedo luchar contra ti." } },
	{ "isaac de kraken/isaakintro.sff", 5, 19, 19, 8, 8, 212, 41, BIANCO, { "Mai! Morirai qui.\nPreparati a subire la furia degli oceani.", "Never! You will die here.\nPrepare to face the fury of the oceans.", "¡Jamás! Morirás aquí.\nPrepárate para la furia de los océanos." } },
	{ "poseidon/intro.sff", 3, 0, 0, 5, 4, 194, 38, TITOLO, { nullptr, "Poseidon's Realm", "El Reino de Poseidón" } },
	{ "poseidon/intro.sff", 3, 1, 1, 5, 5, 255, 54, AZZURRO, { nullptr, "You have come round, Saori", "Has recobrado el sentido, Saori" } },
	{ "poseidon/intro.sff", 3, 2, 2, 54, 5, 304, 54, AZZURRO, { nullptr, "Who are you to worry about that?", "¿Quién eres tú para preocuparte?" } },
	{ "poseidon/intro.sff", 3, 3, 3, 54, 5, 304, 54, AZZURRO, { nullptr, "But you are Julian... so you\nare Poseidon!", "Pero tú eres Julián... ¡así que\ntú eres Poseidón!" } },
	{ "poseidon/intro.sff", 3, 4, 4, 5, 5, 255, 54, AZZURRO, { nullptr, "It matters little. Now rest\nin my humble palace.", "Poco importa. Ahora descansa\nen mi humilde palacio." } },
	{ "poseidon/intro.sff", 3, 5, 5, 54, 5, 304, 54, AZZURRO, { nullptr, "Please, wait!", "¡Espera, por favor!" } },
	{ "poseidon/intro.sff", 3, 6, 6, 54, 5, 304, 54, AZZURRO, { nullptr, "I don't understand: if you mean\nto bend the world to your will,", "No comprendo: si pretendes\ndoblegar el mundo a tu voluntad," } },
	{ "poseidon/intro.sff", 3, 7, 7, 54, 5, 304, 54, AZZURRO, { nullptr, "why keep me prisoner rather\nthan kill me?", "¿por qué me tienes prisionera\ny no prefieres matarme?" } },
	{ "poseidon/intro.sff", 3, 8, 8, 5, 5, 255, 54, AZZURRO, { nullptr, "Kill you? Why should I? Killing\nis vile. My aim is not to take", "¿Matarte? ¿Por qué? Matar es\nvil. Mi fin no es quitarte" } },
	{ "poseidon/intro.sff", 3, 9, 9, 5, 5, 255, 54, AZZURRO, { nullptr, "your life: my aim is to turn\nthe Earth into one single ocean", "la vida: mi fin es convertir\nla Tierra en un solo océano" } },
	{ "poseidon/intro.sff", 3, 10, 10, 5, 5, 255, 54, AZZURRO, { nullptr, "under never-ending rain.\nThe Earth will be mine at last,", "con lluvias continuas.\nLa Tierra será por fin mía," } },
	{ "poseidon/intro.sff", 3, 11, 11, 5, 5, 255, 54, AZZURRO, { nullptr, "ruled by the laws of the sea.\nThe peoples of this planet", "gobernada por las leyes del\nmar. Las gentes de este planeta" } },
	{ "poseidon/intro.sff", 3, 12, 12, 5, 5, 255, 54, AZZURRO, { nullptr, "will fall under my dominion\nor perish.", "caerán bajo mi dominio\no perecerán." } },
	{ "poseidon/intro.sff", 3, 13, 13, 5, 5, 255, 54, AZZURRO, { nullptr, "The Earth will be completely\ncovered by water.", "La Tierra quedará totalmente\ncubierta por las aguas." } },
	{ "poseidon/intro.sff", 3, 14, 14, 5, 5, 255, 54, AZZURRO, { nullptr, "For hundreds and hundreds of years\nno city will be inhabited.", "Durante cientos y cientos de años\nnadie habitará las ciudades." } },
	{ "poseidon/intro.sff", 3, 15, 15, 5, 5, 255, 54, AZZURRO, { nullptr, "I want to rule the world.\nI, Poseidon, who was", "Quiero dominar el mundo.\nYo, Poseidón, que estuve" } },
	{ "poseidon/intro.sff", 3, 16, 16, 5, 5, 255, 54, AZZURRO, { nullptr, "confined to the abyss too long!\nAnd my reign will have no end.", "demasiado tiempo en el abismo.\nY mi reino no tendrá fin." } },
	{ "poseidon/intro.sff", 3, 17, 17, 5, 5, 255, 54, AZZURRO, { nullptr, "The only person who can save\nthe world from ruin is you.", "La única persona que puede salvar\nal mundo de la ruina eres tú." } },
	{ "poseidon/intro.sff", 3, 18, 18, 5, 5, 255, 54, AZZURRO, { nullptr, "Are you ready to sacrifice yourself\nfor the good of mankind, Saori?", "¿Estás dispuesta a sacrificarte\npor el bien de la humanidad, Saori?" } },
	{ "poseidon/intro.sff", 3, 19, 19, 5, 5, 255, 54, AZZURRO, { nullptr, "This is the vital point of my\nempire, and on this pillar I have", "Este es el punto vital de mi\nimperio, y sobre este pilar he" } },
	{ "poseidon/intro.sff", 3, 20, 20, 5, 5, 255, 54, AZZURRO, { nullptr, "built a kingdom. Enter, Saori,\nand put your life at risk.", "edificado un reino. Entra, Saori,\ny pon en peligro tu vida." } },
	{ "poseidon/intro.sff", 3, 21, 21, 5, 5, 255, 54, AZZURRO, { nullptr, "Simple: you must sustain the\npillars of the seven seas. I will", "Sencillo: deberás sostener los\npilares de los siete mares. Haré" } },
	{ "poseidon/intro.sff", 3, 22, 22, 5, 5, 255, 54, AZZURRO, { nullptr, "make the rains and hurricanes\nfall on your young shoulders:", "que las lluvias y los huracanes\ncaigan sobre tus jóvenes hombros:" } },
	{ "poseidon/intro.sff", 3, 23, 23, 5, 5, 255, 54, AZZURRO, { nullptr, "they will carry the weight that\nthe Earth is now bearing.", "soportarán el peso que ahora\nestá soportando la Tierra." } },
	{ "poseidon/intro.sff", 3, 24, 24, 54, 5, 304, 54, AZZURRO, { nullptr, "Of course: my life is devoted to\njustice, for the good of mankind.", "Claro: mi vida está consagrada a\nla justicia, por el bien de todos." } },
	{ "poseidon/intro.sff", 3, 25, 25, 54, 5, 304, 54, AZZURRO, { nullptr, "Show me what I must do.", "Muéstrame qué debo hacer." } },
	{ "poseidon/intro.sff", 3, 26, 26, 54, 5, 304, 54, AZZURRO, { nullptr, "Legends also say that when\nnew threats face mankind", "Dicen además las leyendas que\nante nuevas amenazas para" } },
	{ "poseidon/intro.sff", 3, 27, 27, 54, 5, 304, 54, AZZURRO, { nullptr, "the Saints of the zodiac rise,\nready for anything to", "la humanidad surgen los caballeros\ndel zodiaco, dispuestos a todo por" } },
	{ "poseidon/intro.sff", 3, 28, 28, 54, 5, 304, 54, AZZURRO, { nullptr, "protect Athena and mankind from\nthe forces of evil. As long as", "proteger a Atenea y a los hombres\nde las fuerzas del mal. Mientras" } },
	{ "poseidon/intro.sff", 3, 29, 29, 54, 5, 304, 54, AZZURRO, { nullptr, "the Saints are by my side\nI shall have nothing to fear.", "los caballeros estén a mi lado\nno tendré nada que temer." } },
	{ "poseidon/ending.sff", 14, 0, 0, 54, 5, 304, 54, AZZURRO, { nullptr, "Poseidon, your dream is over.\nAccept your defeat.", "Poseidón, tu sueño se ha\ndesvanecido. Acepta la derrota." } },
	{ "poseidon/ending.sff", 14, 1, 1, 54, 5, 304, 54, AZZURRO, { nullptr, "God of the seas, I see wonder in\nyour eyes. What surprises you:", "Dios de los mares, leo asombro\nen tus ojos. ¿Qué te sorprende:" } },
	{ "poseidon/ending.sff", 14, 2, 2, 54, 5, 304, 54, AZZURRO, { nullptr, "that I am here, or something\nmore important, the sight", "que yo esté aquí o algo\nmás importante, la visión" } },
	{ "poseidon/ending.sff", 14, 3, 3, 54, 5, 304, 54, AZZURRO, { nullptr, "of this amphora, which will seal\nyou in a sleep you hoped was", "de esta ánfora, que te encerrará\nen un sueño que esperabas" } },
	{ "poseidon/ending.sff", 14, 4, 4, 54, 5, 304, 54, AZZURRO, { nullptr, "left behind in the past?", "haber dejado en el pasado?" } },
	{ "poseidon/ending.sff", 14, 5, 5, 54, 5, 304, 54, AZZURRO, { nullptr, "Go back to sleep, for the peace\nof mankind.", "Vuelve a dormir, por la paz\nde los hombres." } },
	{ "poseidon/ending.sff", 14, 6, 6, 5, 5, 255, 54, AZZURRO, { nullptr, "No, it's impossible!!!", "¡¡¡No, no es posible!!!" } },
	{ "poseidon/ending.sff", 14, 7, 7, 6, 5, 304, 54, AZZURRO, { nullptr, "The dark forces have been defeated,\nthe stars now rule over the Earth.", "Las fuerzas oscuras han sido vencidas,\nlas estrellas gobiernan ya la Tierra." } },
	{ "poseidon/ending.sff", 14, 8, 8, 6, 5, 304, 54, AZZURRO, { nullptr, "Poseidon, despot and tyrant, sleeps\na dreamless sleep. Five young", "Poseidón, déspota y tirano, duerme\nun sueño sin sueños. Cinco jóvenes" } },
	{ "poseidon/ending.sff", 14, 9, 9, 6, 5, 304, 54, AZZURRO, { nullptr, "Saints who believe in justice have\nreturned him to the depths of the sea.", "caballeros que creen en la justicia lo\nhan devuelto al abismo del mar." } },
	{ "tethys/tethysintro.sff", 0, 0, 0, 12, 14, 163, 47, MARE, { nullptr, "From the depths\nof the abyss...", "Desde las profundidades\ndel abismo..." } },
	{ "tethys/tethysintro.sff", 0, 1, 1, 155, 14, 306, 47, MARE, { nullptr, "a new threat\nlooms over the Earth...", "una nueva amenaza\nse cierne sobre la Tierra..." } },
	{ "tethys/tethysintro.sff", 0, 2, 2, 155, 16, 305, 48, MARE, { nullptr, "...his realm had slept\nsince the age of myth.", "...su reino dormía desde\nla era mitológica." } },
	{ "tethys/tethysintro.sff", 0, 3, 3, 9, 193, 160, 227, MARE, { nullptr, "Now he has awoken\nto regain his rule...", "Ahora ha despertado para\nrecuperar el dominio..." } },
	{ "tethys/tethysintro.sff", 0, 4, 4, 91, 191, 243, 225, MARE, { "... sulle terre emerse ...\nNettuno, signore dei mari!", "...over dry land:\nPoseidon, lord of the seas!", "...sobre las tierras:\n¡Poseidón, señor de los mares!" } },
	{ "tethys/tethysintro.sff", 0, 5, 5, 8, 9, 259, 46, MARE, { nullptr, "Welcome, Saint...", "Bienvenido, caballero..." } },
	{ "tethys/tethysintro.sff", 0, 6, 6, 8, 9, 259, 46, MARE, { nullptr, "So you are here to challenge\nthe empire of King Poseidon?", "¿Así que vienes a desafiar\nel imperio del rey Poseidón?" } },
	{ "tethys/tethysintro.sff", 0, 7, 7, 8, 9, 259, 46, MARE, { nullptr, "You are a fool! Poseidon's empire\nwas built in the age of myth...", "¡Estás loco! El imperio de Poseidón\nse edificó en la era mitológica..." } },
	{ "tethys/tethysintro.sff", 0, 8, 8, 8, 9, 259, 46, MARE, { nullptr, "there is only one way to destroy\nthe empire of the seven seas...", "solo hay una forma de destruir\nel imperio de los siete mares..." } },
	{ "tethys/tethysintro.sff", 0, 9, 9, 8, 9, 259, 46, MARE, { nullptr, "The realm rests on seven pillars,\none for each ocean of the Earth.", "El reino se apoya en siete pilares,\nuno por cada océano de la Tierra." } },
	{ "tethys/tethysintro.sff", 0, 10, 10, 8, 9, 259, 46, MARE, { nullptr, "Each pillar is guarded by\na General of the seas!", "¡Cada pilar está custodiado\npor un General de los mares!" } },
	{ "tethys/tethysintro.sff", 0, 12, 12, 8, 9, 259, 46, MARE, { nullptr, "After the seven pillars comes the\nmain one, the most important...", "Tras los siete pilares está el pilar\ncentral, el más importante..." } },
	{ "tethys/tethysintro.sff", 0, 14, 14, 8, 9, 259, 46, MARE, { nullptr, "Look... the pillars...\nyou can see them from here...", "Mirad... los pilares...\ndesde aquí podéis verlos..." } },
	{ "tethys/tethysintro.sff", 0, 35, 35, 8, 9, 259, 46, MARE, { nullptr, "You have no hope!\nYou will be lost in your mad race!", "¡No tenéis ninguna esperanza!\n¡Os perderéis en vuestra loca carrera!" } },
	{ "tethys/tethysending.sff", 0, 0, 0, 8, 9, 259, 46, MARE, { nullptr, "Ha ha ha... fools... you thought you\ncould beat the empire of the seas...", "Ja, ja... ilusos... ¿pensabais vencer\nal imperio de los siete mares?" } },
	{ "tethys/tethysending.sff", 0, 1, 1, 8, 9, 259, 46, MARE, { nullptr, "what have you gained?", "¿qué habéis conseguido?" } },
	{ "tethys/tethysending.sff", 0, 2, 2, 8, 9, 259, 46, MARE, { nullptr, "At this very moment the Earth is\nabout to be covered by water...", "En este mismo momento la Tierra\nestá a punto de quedar sumergida..." } },
	{ "tethys/tethysending.sff", 0, 7, 7, 8, 9, 259, 46, MARE, { nullptr, "Ha ha ha... the time has come for the\nWorld to be ruled by the rightful God.", "Ja, ja... ha llegado la hora de que\nel dios justo gobierne el Mundo." } },
	{ "cavallodelmare/baianintro.sff", 0, 2, 2, 159, 186, 309, 220, MARE, { nullptr, "The North Pacific...", "El Pacífico Norte..." } },
	{ "cavallodelmare/baianintro.sff", 0, 4, 4, 159, 186, 309, 220, MARE, { nullptr, "...and its pillar...", "...y su pilar..." } },
	{ "cavallodelmare/baianintro.sff", 0, 15, 15, 8, 9, 259, 46, MARE, { nullptr, "Where are you looking, Saint?", "¿Adónde miras, caballero?" } },
	{ "cavallodelmare/baianintro.sff", 0, 16, 16, 8, 9, 259, 46, MARE, { nullptr, "Welcome to the pillar\nof the North Pacific...", "Bienvenido al pilar\ndel Pacífico Norte..." } },
	{ "cavallodelmare/baianintro.sff", 0, 17, 17, 8, 9, 259, 46, MARE, { "io, Cavallo del Mare,\nne sono il custode ...", "I, Baian of the Sea Horse,\nam its guardian...", "yo, Baian de Caballo Marino,\nsoy su guardián..." } },
	{ "cavallodelmare/baianintro.sff", 0, 26, 26, 8, 9, 259, 46, MARE, { nullptr, "The pillar is indestructible, but if\nyou insist you will have to beat me...", "El pilar es indestructible, pero si\ninsistes tendrás que vencerme..." } },
	{ "cavallodelmare/baianintro.sff", 0, 27, 27, 8, 9, 259, 46, MARE, { nullptr, "Will you be able to resist me?", "¿Serás capaz de resistirme?" } },
	{ "cavallodelmare/baianending.sff", 0, 0, 0, 8, 9, 259, 46, MARE, { nullptr, "Ha ha ha... just as expected,\nboth the pillar and its guardian", "Ja, ja... como estaba previsto,\ntanto el pilar como su guardián" } },
	{ "cavallodelmare/baianending.sff", 0, 1, 1, 8, 9, 259, 46, MARE, { nullptr, "are invincible!", "¡son invencibles!" } },
	{ "cavallodelmare/baianending.sff", 0, 2, 2, 8, 9, 259, 46, MARE, { nullptr, "The power that comes from\nthe Sea Horse is unique...", "La fuerza que viene del\nCaballo Marino es única..." } },
	{ "cavallodelmare/baianending.sff", 0, 4, 4, 8, 9, 259, 46, MARE, { nullptr, "The other Generals and I will\nalways defend King Poseidon!", "¡Los demás Generales y yo siempre\ndefenderemos al rey Poseidón!" } },
	{ "kikijamir/kikiintro.sff", 0, 1, 1, 36, 10, 286, 46, MARE, { nullptr, "Jamir... a desolate land, also known\nas the \"desert of the Saints\"...", "Jamir... una tierra desolada, llamada\ntambién \"desierto de los caballeros\"..." } },
	{ "kikijamir/kikiintro.sff", 0, 2, 2, 36, 10, 286, 46, MARE, { nullptr, "They say a man lives in these\nparts... the great Mu...", "Se dice que en estos lugares\nvive un hombre... el gran Mu..." } },
	{ "kikijamir/kikiintro.sff", 0, 4, 4, 31, 9, 281, 45, MARE, { nullptr, "They also say he is the only one\nwho can repair the Cloths...", "También se dice que es el único\ncapaz de reparar las armaduras..." } },
	{ "kikijamir/kikiintro.sff", 0, 11, 11, 8, 9, 259, 46, MARE, { nullptr, "Who are you, stranger? I bet\nyou want your Cloth repaired.", "¿Quién eres, forastero? Seguro que\nquieres reparar tu armadura." } },
	{ "kikijamir/kikiintro.sff", 0, 12, 12, 8, 9, 259, 46, MARE, { nullptr, "You are reckless! But the desert of\nthe Saints is not the only obstacle!", "¡Eres un temerario! ¡Pero el desierto\nno es el único obstáculo!" } },
	{ "kikijamir/kikiintro.sff", 0, 13, 13, 8, 9, 259, 46, MARE, { nullptr, "Get ready! Ha ha ha", "¡Prepárate! Ja, ja, ja" } },
	{ "kikijamir/kikiending.sff", 0, 1, 1, 8, 9, 259, 46, MARE, { nullptr, "Go away, you are a disgrace...\nyou don't deserve to be called a Saint!", "Vete, eres una vergüenza... ¡no\nmereces el título de caballero!" } },
	{ "kikijamir/kikiending.sff", 0, 2, 2, 8, 9, 259, 46, MARE, { nullptr, "My brother Mu would never have\nhelped someone like you...", "Mi hermano Mu nunca habría\nayudado a alguien como tú..." } },
	{ "kikijamir/kikiending.sff", 0, 3, 3, 8, 9, 259, 46, MARE, { nullptr, "Never show your face again...\nha ha", "No vuelvas a aparecer nunca más...\nja, ja" } },
	{ "ending/endingshion.sff", 0, 58, 90, 0, 211, 319, 229, SOTTOTITOLO, { "Duecentoquarantatré anni fa...", "Two hundred and forty-three years ago...", nullptr } },
	{ "ending/endingshion.sff", 0, 91, 127, 0, 211, 319, 229, SOTTOTITOLO, { "... dopo la sanguinosa battaglia contro Hades...", "...after the bloody battle against Hades...", nullptr } },
	{ "ending/endingshion.sff", 0, 138, 168, 0, 198, 319, 229, SOTTOTITOLO, { "... come unici sopravvissuti, in preparazione\nalla prossima Guerra Sacra...", "...as the only survivors, in preparation\nfor the next Holy War...", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 0, 95, 10, SCHEDA, { "Nome: Micene", "Name: Aiolos", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 29, 130, 45, SCHEDA, { "Costellazione: Sagittario", "Constellation: Sagittarius", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 48, 137, 61, SCHEDA, { "Età: morto a 14 anni", "Age: died at 14", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 64, 100, 76, SCHEDA, { "Altezza: 187 cm", "Height: 187 cm", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 80, 100, 93, SCHEDA, { "Peso: 85 kg", "Weight: 85 kg", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 96, 156, 108, SCHEDA, { "Nascita: 30 novembre", "Birthday: November 30", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 112, 110, 124, SCHEDA, { "Gruppo sanguigno: 0", "Blood type: O", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 128, 236, 140, SCHEDA, { "Paese di origine: Grecia", "Birthplace: Greece", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 144, 236, 156, SCHEDA, { "Addestramento: Grande Tempio, Grecia", "Training: Sanctuary, Greece", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 160, 236, 172, SCHEDA, { "Colpo segreto:", "Special technique:", nullptr } },
	{ "aioros de sagitario/intro.sff", 3, 0, 0, 0, 175, 236, 185, SCHEDA, { "Tuono Atomico", "Atomic Thunderbolt", nullptr } },
	{ "capella/intro.sff", 1, 1, 1, 190, 2, 316, 18, CARTELLO_NOME, { "Agape dell'Auriga", nullptr, "Capella de Auriga" } },
	{ "capella/intro.sff", 1, 1, 1, 45, 17, 316, 30, CARTELLO, { "183 cm    17 anni    paese: Grecia", nullptr, "183 cm    17 años    país: Grecia" } },
	{ "capella/intro.sff", 1, 1, 1, 45, 31, 316, 43, CARTELLO, { "80 kg    allenato in Grecia    nato il 21 agosto", nullptr, "80 kg    entrenado en Grecia    nació el 21 de agosto" } },
	{ "misty/intro.sff", 1, 1, 1, 145, 2, 316, 18, CARTELLO_NOME, { "Eris della Lucertola", nullptr, "Misty de Lagarto" } },
	{ "misty/intro.sff", 1, 1, 1, 45, 17, 316, 30, CARTELLO, { "180 cm    16 anni    paese: Francia", nullptr, "180 cm    16 años    país: Francia" } },
	{ "misty/intro.sff", 1, 1, 1, 45, 31, 316, 43, CARTELLO, { "68 kg    allenato in Costa Azzurra    nato l'11 ottobre", nullptr, "68 kg    entrenado en la Costa Azul    nació el 11 de octubre" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 0, 45, 8, MOSSA, { "PRESA", nullptr, "AGARRE" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 26, 93, 37, MOSSA, { "LANCIO DEL DISCO", nullptr, "LANZAR DISCO" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 55, 73, 66, MOSSA, { "CALCIO", nullptr, "PATADA" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 84, 109, 95, MOSSA, { "MONTANTE COL DISCO", nullptr, "GANCHO CON DISCO" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 113, 85, 124, MOSSA, { "CALCIO ROTANTE", nullptr, "PATADA GIRATORIA" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 142, 77, 153, MOSSA_DIFESA, { "SUPER PARATA", nullptr, "SUPER BLOQUEO" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 171, 118, 182, MOSSA_SUPER, { "DISCO URAGANO", nullptr, "DISCO HURACAN" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 199, 106, 210, MOSSA_SUPER, { "DISCHI MULTIPLI", nullptr, "DISCOS MULTIPLES" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 228, 80, 239, MOSSA_SUPER, { "100 DISCHI", nullptr, "100 DISCOS" } },
	{ "capella/intro.sff", 3, 0, 0, 0, 257, 106, 265, MOSSA_FINALE, { "ESPLOSIONE COSMICA", nullptr, "EXPLOSION COSMICA" } },
	{ "capella/intro.sff", 3, 0, 0, 116, 55, 143, 66, MOSSA, { "(ARIA)", nullptr, "(AIRE)" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 0, 46, 8, MOSSA, { "PRESA", nullptr, "AGARRE" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 24, 89, 35, MOSSA, { "CALCIO VERTICALE", nullptr, "PATADA VERTICAL" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 50, 68, 61, MOSSA, { "CALCIO INDIETRO", nullptr, "PATADA ATRAS" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 76, 73, 87, MOSSA, { "GOMITATA", nullptr, "CODAZO" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 102, 73, 113, MOSSA, { "CALCIO", nullptr, "PATADA" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 128, 68, 139, MOSSA, { "URAGANO", nullptr, "HURACAN" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 154, 78, 165, MOSSA_DIFESA, { "SUPER PARATA", nullptr, "SUPER BLOQUEO" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 179, 145, 190, MOSSA_SUPER, { "MARVEL TRIPPER (ORIZZONTALE)", nullptr, "MARVEL TRIPPER (HORIZONTAL)" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 205, 136, 216, MOSSA_SUPER, { "MARVEL TRIPPER (VERTICALE)", nullptr, "MARVEL TRIPPER (VERTICAL)" } },
	{ "misty/intro.sff", 3, 0, 0, 0, 257, 107, 265, MOSSA_FINALE, { "ESPLOSIONE COSMICA", nullptr, "EXPLOSION COSMICA" } },
	{ "misty/intro.sff", 3, 0, 0, 114, 102, 142, 113, MOSSA, { "(ARIA)", nullptr, "(AIRE)" } },
};

static vector<Frase> gFrasiFinale;	// quelle dei finali aggiunti da noi
static vector<const Frase*> gFrasi;	// quelle del filmato che si sta caricando
static void* gCarattere;

static string inMinuscolo(string t) {
	for (auto& c : t) c = c == '\\' ? '/' : char(tolower((unsigned char)c));
	return t;
}

// Il carattere si disegna un byte per lettera: qui le accentate diventano un byte solo.
static vector<string> dividiRighe(const char* tTesto) {
	vector<string> righe(1);
	for (auto c = (const unsigned char*)tTesto; *c; c++) {
		if (*c == '\n') righe.emplace_back();
		else if ((*c == 0xC2 || *c == 0xC3) && c[1]) { righe.back() += char(((*c & 3) << 6) | (c[1] & 0x3F)); c++; }
		else righe.back() += char(*c);
	}
	return righe;
}

static uint32_t mescola(uint32_t tSotto, uint32_t tSopra, uint32_t a) {
	const uint32_t sotto = tSotto >> 24, alfa = a + sotto * (255 - a) / 255;
	if (!alfa) return 0;
	uint32_t esito = alfa << 24;
	for (int s = 0; s < 24; s += 8) {
		const uint32_t v = (((tSopra >> s) & 255) * a + ((tSotto >> s) & 255) * (sotto * (255 - a) / 255)) / alfa;
		esito |= min(255u, v) << s;
	}
	return esito;
}

static void pulisci(const Frase& f, int w, uint32_t* p) {
	if (f.mStile.mFondo != SFUMATO) {
		for (int y = f.mY0; y <= f.mY1; y++) fill(p + y * w + f.mX0, p + y * w + f.mX1 + 1, f.mStile.mFondo);
		return;
	}
	const auto inchiostro = [](uint32_t c) { return int(c & 255) - int((c >> 16) & 255) > 14; };
	for (int y = f.mY0; y <= f.mY1; y++) for (int x = f.mX0; x <= f.mX1; x++) {
		if (!inchiostro(p[y * w + x])) continue;
		int s = x - 1, d = x + 1;
		while (s > f.mX0 && inchiostro(p[y * w + s])) s--;
		while (d < f.mX1 && inchiostro(p[y * w + d])) d++;
		p[y * w + x] = inchiostro(p[y * w + d]) ? p[y * w + s] : p[y * w + s] == 0 ? p[y * w + d] : mescola(p[y * w + s], p[y * w + d], uint32_t(255 * (x - s) / (d - s)));
	}
}

static void scrivi(const Frase& f, int w, uint32_t* p, const char* tTesto) {
	const auto righe = dividiRighe(tTesto);
	const auto& stile = f.mStile;
	const int largo = f.mX1 - f.mX0 + 1, alto = f.mY1 - f.mY0 + 1;
	int punti = stile.mAltezza;
	for (; punti > 6; punti--) {
		cambiaDimensioneFont(gCarattere, float(punti));
		int massimo = 0;
		for (const auto& r : righe) massimo = max(massimo, larghezzaTesto(gCarattere, r.c_str()));
		if (massimo + 2 <= largo) break;
	}
	cambiaDimensioneFont(gCarattere, float(punti));
	const int passo = min(punti + 3, alto / int(righe.size()));
	int y = f.mY0 + (alto - passo * int(righe.size())) / 2;
	for (const auto& r : righe) {
		vector<uint32_t> segno;
		int sw, sh;
		disegnaTesto(gCarattere, r.c_str(), segno, sw, sh);
		const int spazio = largo - sw;
		const int x = f.mX0 + (stile.mLato < 0 ? 1 : stile.mLato ? spazio - 1 : spazio / 2);
		const int su = y + (passo - sh) / 2;
		for (int j = 0; j < sh; j++) for (int i = 0; i < sw; i++) {
			const int px = x + i, py = su + j;
			if (px < f.mX0 || px > f.mX1 || py < f.mY0 || py > f.mY1) continue;
			uint32_t a = segno[j * sw + i] >> 24;
			if (stile.mGrassetto && i) a = min(255u, a + (segno[j * sw + i - 1] >> 24) * 3 / 5);
			if (a) p[py * w + px] = mescola(p[py * w + px], stile.mInchiostro, a);
		}
		y += passo;
	}
}

static bool ritocca(int tGruppo, int tImmagine, int w, int h, uint32_t* tPunti) {
	bool toccata = false;
	for (const auto f : gFrasi) {
		if (f->mGruppo != tGruppo || tImmagine < f->mPrima || tImmagine > f->mUltima || f->mX1 >= w || f->mY1 >= h) continue;
		toccata = true;
		if (!tPunti) break; // si voleva solo sapere se c'e' da fare
		pulisci(*f, w, tPunti);
		scrivi(*f, w, tPunti, f->mTesti[getLingua()]);
	}
	return toccata;
}

// I finali aggiunti da noi hanno riquadri vuoti: le frasi dipendono solo dal cavaliere, scritto nel nome del file.
static void preparaFinale(const string& tFile) {
	static const char* fine[3] = { "Fine", "The End", "Fin" };
	static const char* autore[3] = { "Personaggio realizzato da", "Character created by", "Personaje creado por" };
	gFrasiFinale.clear();
	for (const auto& f : FINALI) {
		if (tFile != string("finale_") + f.mCavaliere + ".sff") continue;
		for (int k = 0; k < 3; k++) gFrasiFinale.push_back({ "", 1, k, k, 7, 7, 250, 42, CREMA, { f.mFrasi[k][0], f.mFrasi[k][1], f.mFrasi[k][2] } });
		gFrasiFinale.push_back({ "", 2, 0, 0, 100, 60, 326, 100, FINE, { fine[0], fine[1], fine[2] } });
		gFrasiFinale.push_back({ "", 2, 0, 0, 100, 122, 326, 138, FINE_AUTORE, { autore[0], autore[1], autore[2] } });
	}
	for (const auto& f : gFrasiFinale) gFrasi.push_back(&f);
}

void iniziaStorieTradotte(const string& tFileDef, const string& tFileImmagini) {
	gFrasi.clear();
	if (getLingua() == LINGUA_ORIGINALE) return;
	auto intero = inMinuscolo(tFileDef);
	intero = intero.substr(0, intero.rfind('/') + 1) + inMinuscolo(tFileImmagini);
	for (const auto& f : FRASI) {
		const string coda = string("/") + f.mFile;
		if (f.mTesti[getLingua()] && intero.size() >= coda.size() && !intero.compare(intero.size() - coda.size(), coda.size(), coda)) gFrasi.push_back(&f);
	}
	preparaFinale(intero.substr(intero.rfind('/') + 1));
	if (gFrasi.empty()) return;
	gCarattere = caricaFont("riserva.ttf", 13);
	if (gCarattere) setMugenSpriteRetoucher(ritocca);
}

void finisciStorieTradotte() {
	setMugenSpriteRetoucher(nullptr);
	if (gCarattere) liberaFont(gCarattere);
	gCarattere = nullptr;
}
