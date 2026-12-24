# Level 173 from 171 (Dec 24, Allebale): the level's name, description and episode names in the launcher's other
# languages (names, descriptions, episodes[i].names: the launcher writes them to level.ini as name.sv = ..., and the
# game shows the ones in its language)
import json, sys
L = json.load(open(sys.argv[1]))
CODES = ['fr', 'de', 'es', 'it', 'pl', 'pt-br', 'sv']
NAME = ['Le village du Père Noël', 'Das Dorf des Weihnachtsmanns', 'La aldea de Papá Noel', 'Il villaggio di Babbo Natale',
        'Wioska Mikołaja', 'A vila do Papai Noel', 'Tomtens by']
DESCRIPTION = [
    "Aide le Père Noël à sauver Noël de Bowser Jr. Visite un village de Noël enneigé et l'atelier du Père Noël.",
    'Hilf dem Weihnachtsmann, Weihnachten vor Bowser Jr. zu retten. Besuche ein verschneites Weihnachtsdorf und die Werkstatt des Weihnachtsmanns.',
    'Ayuda a Papá Noel a salvar la Navidad de Bowser Jr. Visita una aldea navideña nevada y el taller de Papá Noel.',
    'Aiuta Babbo Natale a salvare il Natale da Bowser Jr. Visita un villaggio natalizio innevato e il laboratorio di Babbo Natale.',
    'Pomóż Mikołajowi uratować święta przed Bowserem Jr. Odwiedź zaśnieżoną świąteczną wioskę i warsztat Mikołaja.',
    'Ajude o Papai Noel a salvar o Natal do Bowser Jr. Visite uma vila de Natal com neve e a oficina do Papai Noel.',
    'Hjälp Tomten att rädda julen från Bowser Jr. Besök en snöig julby och Tomtens verkstad.']
EPISODES = [  # fr, de, es, it, pl, pt-br, sv
    ['Les gnomes sur le château', 'Gnome auf der Burg', 'Gnomos en el castillo', 'Gnomi sul castello', 'Gnomy na zamku',
     'Gnomos no castelo', 'Gnomer på slottet'],
    ["L'atelier du Père Noël", 'Die Werkstatt des Weihnachtsmanns', 'El taller de Papá Noel', 'Il laboratorio di Babbo Natale',
     'Warsztat Mikołaja', 'A oficina do Papai Noel', 'Tomtens verkstad'],
    ['La course de luge', 'Das Schlittenrennen', 'La carrera de trineos', 'La gara di slitte', 'Wyścig sań', 'A corrida de trenó',
     'Kälkloppet'],
    ['La grotte de glace (bêta)', 'Die Eishöhle (Beta)', 'La cueva de hielo (beta)', 'La grotta di ghiaccio (beta)',
     'Lodowa jaskinia (beta)', 'A caverna de gelo (beta)', 'Isgrottan (beta)'],
    ['Le grand match de hockey', 'Das große Hockeyspiel', 'El gran partido de hockey', 'La grande partita di hockey',
     'Wielki mecz hokeja', 'O grande jogo de hóquei', 'Den stora hockeymatchen'],
    ['Super Mario Bros'] * 7,
    ['Les pièces rouges', 'Die roten Münzen', 'Las monedas rojas', 'Le monete rosse', 'Czerwone monety', 'As moedas vermelhas',
     'De röda mynten'],
    ['Krampus et la chèvre de Noël', 'Krampus und der Julbock', 'Krampus y la cabra de Navidad', 'Krampus e la capra di Natale',
     'Krampus i świąteczny kozioł', 'Krampus e o bode de Natal', 'Krampus och julbocken']]
L['names'] = dict(zip(CODES, NAME))
L['descriptions'] = dict(zip(CODES, DESCRIPTION))
assert len(L['episodes']) == len(EPISODES)
for episode, names in zip(L['episodes'], EPISODES):
    episode['names'] = dict(zip(CODES, names))
print(L['name'], '->', L['names']['sv'], [e['names']['sv'] for e in L['episodes']])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'), ensure_ascii=False)
