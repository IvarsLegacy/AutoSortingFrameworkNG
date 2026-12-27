Scriptname ASFNG_MultiSubProfileTrigger extends ObjectReference

String Property ProfileName = "SortTest" Auto
String Property SubProfilesCSV Auto
; Beispiel: "ArmorAll,Weapons,Potions"

Event OnActivate(ObjectReference akActionRef)
    if akActionRef == Game.GetPlayer()
Debug.Notification("Sorting")
        AutoSortingFrameworkNG.SortSubProfiles(ProfileName, SubProfilesCSV)
    endif
EndEvent