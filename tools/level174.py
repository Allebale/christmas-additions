# Level 174 from 173 (Dec 26, Allebale): the level's name, description and episode names in Danish and Norwegian
# (bokmål) too, the launcher's new languages (names.da, names.nb ...: level.ini's name.da = ...)
import json, sys
L = json.load(open(sys.argv[1]))
L['names'].update(da='Julemandens landsby', nb='Julenissens landsby')
L['descriptions'].update(
    da='Hjælp Julemanden med at redde julen fra Bowser Jr. Besøg en snedækket juleby og Julemandens værksted.',
    nb='Hjelp Julenissen å redde julen fra Bowser Jr. Besøk en snødekt juleby og Julenissens verksted.')
EPISODES = [  # da, nb
    ['Gnomer på slottet', 'Gnomer på slottet'], ['Julemandens værksted', 'Julenissens verksted'],
    ['Kælkeløbet', 'Akeløpet'], ['Isgrotten (beta)', 'Isgrotten (beta)'],
    ['Den store hockeykamp', 'Den store hockeykampen'], ['Super Mario Bros', 'Super Mario Bros'],
    ['De røde mønter', 'De røde myntene'], ['Krampus og julebukken', 'Krampus og julebukken']]
assert len(L['episodes']) == len(EPISODES)
for episode, (da, nb) in zip(L['episodes'], EPISODES):
    episode['names'].update(da=da, nb=nb)
print(L['names']['da'], L['names']['nb'], [e['names']['nb'] for e in L['episodes']])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'), ensure_ascii=False)
