#pragma once
// Le frasi dei finali aggiunti da noi (vedi strumenti/aggiungi-filmati.py): tre per ogni cavaliere,
// in italiano, inglese e spagnolo. Le immagini si chiamano "finale_<cavaliere>.sff".

struct Finale {
	const char* mCavaliere;
	const char* mFrasi[3][3];	// frase, lingua
};

static const Finale FINALI[] = {
	{ "pegasus", {
		{ "È finita. Quante volte sono caduto,\ne quante volte mi sono rialzato!", "It's over. How many times I fell,\nand how many times I stood up again!", "Se acabó. ¡Cuántas veces caí\ny cuántas me volví a levantar!" },
		{ "Non ero il più forte: avevo degli amici\nche credevano in me.", "I was not the strongest: I had friends\nwho believed in me.", "No era el más fuerte: tenía amigos\nque creían en mí." },
		{ "Finché Atena avrà bisogno di me,\nPegasus tornerà a volare!", "As long as Athena needs me,\nPegasus will fly again!", "Mientras Atenea me necesite,\n¡Pegaso volverá a volar!" } } },
	{ "sirio", {
		{ "La cascata dei Cinque Picchi scorre\ncome sempre. Sono tornato a casa.", "The waterfall of the Five Old Peaks\nflows as always. I am home again.", "La cascada de los Cinco Picos fluye\ncomo siempre. He vuelto a casa." },
		{ "Maestro, ora ho capito: la vera forza\nè combattere per gli altri.", "Master, now I understand: true strength\nis fighting for others.", "Maestro, ahora lo entiendo: la verdadera\nfuerza es luchar por los demás." },
		{ "Il Dragone riposa, ma se un amico\nchiama risalirà la cascata!", "The Dragon rests, but if a friend calls\nit will climb the waterfall again!", "El Dragón descansa, pero si un amigo\nllama, ¡remontará la cascada!" } } },
	{ "cristal", {
		{ "Siberia, terra di ghiacci eterni...\nQui è cominciato tutto.", "Siberia, land of eternal ice...\nThis is where it all began.", "Siberia, tierra de hielos eternos...\nAquí empezó todo." },
		{ "Mamma, non piango più il passato:\nho imparato a guardare avanti.", "Mother, I no longer weep for the past:\nI have learned to look ahead.", "Mamá, ya no lloro por el pasado:\nhe aprendido a mirar adelante." },
		{ "Il mio cosmo è freddo come il ghiaccio,\nma il cuore del Cigno è caldo!", "My cosmo is as cold as ice,\nbut the heart of the Swan is warm!", "Mi cosmo es frío como el hielo,\n¡pero el corazón del Cisne es cálido!" } } },
	{ "andromeda", {
		{ "Non ho mai amato combattere.\nOgni ferita inferta ha ferito anche me.", "I have never loved fighting.\nEvery wound I dealt has hurt me too.", "Nunca me ha gustado luchar.\nCada herida que causé me dolió a mí." },
		{ "Ma se è per difendere la pace e chi amo,\nla mia catena non esiterà.", "But to defend peace and those I love,\nmy chain will not hesitate.", "Pero para defender la paz y a los míos,\nmi cadena no dudará." },
		{ "Fratello, amici: spero che questa\nsia davvero l'ultima battaglia.", "Brother, friends: I hope this\nwas truly the last battle.", "Hermano, amigos: espero que esta\nhaya sido la última batalla." } } },
	{ "phoenix", {
		{ "Sono tornato dall'inferno più volte\ndi quante ne possa contare.", "I have come back from hell more times\nthan I can count.", "He vuelto del infierno más veces\nde las que puedo contar." },
		{ "Non cercatemi per festeggiare:\nla Fenice vola da sola.", "Don't look for me to celebrate:\nthe Phoenix flies alone.", "No me busquéis para celebrarlo:\nel Fénix vuela solo." },
		{ "Ma se mio fratello sarà in pericolo,\nrinascerò dalle mie ceneri!", "But if my brother is ever in danger,\nI will rise from my ashes!", "Pero si mi hermano corre peligro,\n¡renaceré de mis cenizas!" } } },
	{ "mur", {
		{ "Nel silenzio dello Jamir riparo\nle armature di chi ha combattuto.", "In the silence of Jamir I repair\nthe Cloths of those who fought.", "En el silencio de Jamir reparo\nlas armaduras de los que lucharon." },
		{ "Ogni crepa racconta il coraggio\ndi un cavaliere.", "Every crack tells the courage\nof a Saint.", "Cada grieta cuenta el valor\nde un caballero." },
		{ "La prima casa è salva. E finché ci sarò\nio, nessun nemico la passerà.", "The first house is safe. And while I am\nhere, no enemy shall pass.", "La primera casa está a salvo. Mientras\nyo esté aquí, nadie pasará." } } },
	{ "toro", {
		{ "Ah ah ah! Che battaglia!\nErano anni che non mi divertivo così!", "Ha ha ha! What a battle!\nI haven't had such fun in years!", "¡Ja, ja, ja! ¡Qué batalla!\n¡Hacía años que no me divertía así!" },
		{ "La forza non serve a schiacciare i deboli,\nma a proteggerli.", "Strength is not for crushing the weak,\nbut for protecting them.", "La fuerza no sirve para aplastar\na los débiles, sino para protegerlos." },
		{ "Le mie braccia restano incrociate...\nma il Toro è sempre pronto alla carica!", "My arms stay crossed... but the Bull\nis always ready to charge!", "Mis brazos siguen cruzados...\n¡pero el Toro siempre está listo!" } } },
	{ "gemini", {
		{ "Due anime hanno combattuto in me:\nuna di luce, una di tenebra.", "Two souls have fought within me:\none of light, one of darkness.", "Dos almas han luchado en mí:\nuna de luz y otra de tinieblas." },
		{ "Ho vinto ogni nemico, ma il più\nterribile ero io stesso.", "I defeated every enemy, but the most\nterrible one was myself.", "He vencido a todos los enemigos,\npero el más terrible era yo mismo." },
		{ "Atena, perdonami. Da oggi il mio cosmo\nbrillerà soltanto per te.", "Athena, forgive me. From today\nmy cosmo will shine only for you.", "Atenea, perdóname. Desde hoy\nmi cosmo brillará solo por ti." } } },
	{ "cancer", {
		{ "Tutti parlano di giustizia.\nPer me conta solo chi resta in piedi.", "Everyone talks about justice. For me\nonly the last man standing counts.", "Todos hablan de justicia. Para mí\nsolo cuenta quien queda en pie." },
		{ "E oggi in piedi ci sono io!\nLe anime dell'Ade lo sanno bene.", "And today that man is me!\nThe souls of Hades know it well.", "¡Y hoy ese soy yo!\nLas almas del Hades lo saben bien." },
		{ "Eppure la mia armatura brilla ancora...\nForse non sono del tutto perduto.", "And yet my Cloth still shines...\nMaybe I am not completely lost.", "Y sin embargo mi armadura aún brilla...\nQuizá no esté del todo perdido." } } },
	{ "ioria", {
		{ "Per anni mi hanno chiamato\nil fratello del traditore.", "For years they called me\nthe traitor's brother.", "Durante años me llamaron\nel hermano del traidor." },
		{ "Oggi tutti conoscono la verità:\nMicene era il migliore di noi.", "Today everyone knows the truth:\nAiolos was the best of us.", "Hoy todos conocen la verdad:\nAioros era el mejor de nosotros." },
		{ "Fratello, il ruggito del Leone\nporta anche il tuo nome!", "Brother, the roar of the Lion\ncarries your name too!", "Hermano, ¡el rugido del León\nlleva también tu nombre!" } } },
	{ "virgo", {
		{ "Vittoria e sconfitta, vita e morte:\ntutto scorre come l'acqua di un fiume.", "Victory and defeat, life and death:\nall flows like the water of a river.", "Victoria y derrota, vida y muerte:\ntodo fluye como el agua de un río." },
		{ "Ho aperto gli occhi una volta sola,\ne ho visto il cuore degli uomini.", "I opened my eyes only once,\nand I saw the hearts of men.", "Abrí los ojos una sola vez\ny vi el corazón de los hombres." },
		{ "Ora posso tornare a meditare.\nChe la pace sia con voi.", "Now I can return to my meditation.\nPeace be with you.", "Ahora puedo volver a meditar.\nQue la paz sea con vosotros." } } },
	{ "libra", {
		{ "Per oltre due secoli ho atteso,\nseduto davanti a questa cascata.", "For over two centuries I waited,\nsitting before this waterfall.", "Durante más de dos siglos esperé,\nsentado ante esta cascada." },
		{ "Le armi di Libra si usano solo per la\ngiustizia, e oggi giustizia è fatta.", "The weapons of Libra serve justice\nalone, and today justice is done.", "Las armas de Libra solo sirven a la\njusticia, y hoy se ha hecho justicia." },
		{ "Sirio, allievo mio: il futuro\nappartiene a voi giovani.", "Shiryu, my pupil: the future\nbelongs to you young ones.", "Shiryu, discípulo mío: el futuro\nos pertenece a los jóvenes." } } },
	{ "scorpio", {
		{ "Quindici punture, come le stelle\ndella mia costellazione.", "Fifteen stings, like the stars\nof my constellation.", "Quince picaduras, como las estrellas\nde mi constelación." },
		{ "Ai nemici lascio sempre una scelta:\nla resa o la morte.", "I always leave my enemies a choice:\nsurrender or death.", "A mis enemigos siempre les dejo\nelegir: rendirse o morir." },
		{ "Ma a chi combatte col cuore, lo\nScorpione sa rendere onore.", "But to those who fight with their heart,\nthe Scorpion pays honor.", "Pero a quien lucha con el corazón,\nel Escorpión sabe rendirle honor." } } },
	{ "micene", {
		{ "Quella notte portai via una bambina,\ne con lei la speranza del mondo.", "That night I carried away a baby girl,\nand with her the hope of the world.", "Aquella noche me llevé a una niña,\ny con ella la esperanza del mundo." },
		{ "Non ho rimpianti: la mia freccia\nha trovato il suo bersaglio.", "I have no regrets: my arrow\nhas found its target.", "No me arrepiento de nada:\nmi flecha ha encontrado su blanco." },
		{ "Ragazzi che siete giunti fin qui,\nvi affido Atena!", "Young ones who have come this far,\nI entrust Athena to you!", "Jóvenes que habéis llegado hasta aquí,\n¡os confío a Atenea!" } } },
	{ "capricorn", {
		{ "Nel mio braccio vive Excalibur,\nla spada che taglia ogni cosa.", "Excalibur lives in my arm,\nthe sword that cuts all things.", "En mi brazo vive Excalibur,\nla espada que lo corta todo." },
		{ "Una spada però non sceglie:\nè il cavaliere che deve farlo.", "But a sword does not choose:\nit is the Saint who must.", "Pero una espada no elige:\nes el caballero quien debe hacerlo." },
		{ "Io ho scelto. Excalibur sarà\nper sempre la spada di Atena.", "I have chosen. Excalibur will be\nAthena's sword forever.", "Yo ya he elegido. Excalibur será\npara siempre la espada de Atenea." } } },
	{ "acquarius", {
		{ "Un cavaliere dei ghiacci deve restare\nfreddo, qualunque cosa accada.", "A Saint of ice must remain cold,\nwhatever happens.", "Un caballero de los hielos debe ser\nfrío, pase lo que pase." },
		{ "Così ho insegnato a Cristal...\neppure è lui che ha insegnato a me.", "So I taught Hyoga...\nand yet he was the one who taught me.", "Así se lo enseñé a Hyoga...\ny sin embargo fue él quien me enseñó." },
		{ "Allievo mio, hai superato il maestro.\nNon potrei esserne più fiero.", "My pupil, you surpassed your master.\nI could not be prouder.", "Discípulo mío, superaste al maestro.\nNo podría estar más orgulloso." } } },
	{ "fish", {
		{ "Anche la più bella delle rose\nnasconde le sue spine.", "Even the most beautiful rose\nhides its thorns.", "Incluso la más bella de las rosas\nesconde sus espinas." },
		{ "Il mio giardino protegge il Tempio:\nnessuno lo attraversa due volte.", "My garden protects the Sanctuary:\nno one crosses it twice.", "Mi jardín protege el Santuario:\nnadie lo cruza dos veces." },
		{ "Oggi le rose sono sbocciate bianche.\nÈ il colore della pace.", "Today the roses have bloomed white.\nIt is the color of peace.", "Hoy las rosas han florecido blancas.\nEs el color de la paz." } } },
};
