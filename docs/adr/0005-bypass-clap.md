# 0005 — Séparer les deux bypass en CLAP

Le projet Convect-native.RPP enregistrait bien la valeur interne 1 dans ConvectState avec le FX activé. Le pont publiait CLAP_PARAM_IS_BYPASS via getBypassParameter(). REAPER 7.86 fusionnait alors les deux commandes et le signal restait traité à la réouverture.

Le processeur utilise is_clap du pont pour renvoyer nullptr uniquement dans ce format. Le booléen Bypass reste automatisable, avec le même identifiant et le même XML v1. Le moteur conserve sa compensation du signal sec. AU et VST3 conservent leur déclaration de bypass. Aucun changement de sous-module.

Dans une ancienne session où les deux bypass étaient engagés, il faut désormais réactiver le FX et désactiver le bypass interne pour retrouver le traitement. Aucun état utilisateur n’est réécrit à la migration.

HostLatency_CLAP contrôle les attributs du paramètre dans le bundle. Le scénario REAPER active le bypass interne en laissant le FX actif. Le rendu doit reproduire les deux canaux du pad après réouverture.
