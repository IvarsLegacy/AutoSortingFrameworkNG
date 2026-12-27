Scriptname ASFNG_SubProfileTrigger extends ObjectReference

String Property ProfileName Auto
String Property SubProfile Auto

Event OnActivate(ObjectReference akActionRef)
    if akActionRef == Game.GetPlayer()
        Debug.Notification("Sorting")
        AutoSortingFrameworkNG.SortProfile(ProfileName, SubProfile)
    endif
EndEvent