Scriptname ASFNG_SortAllTrigger extends ObjectReference

String Property ProfileName = "SortTest" Auto

Event OnActivate(ObjectReference akActionRef)
    If akActionRef == Game.GetPlayer()
Debug.Notification("Sorting")
        AutoSortingFrameworkNG.SortAll(ProfileName)
    EndIf
EndEvent