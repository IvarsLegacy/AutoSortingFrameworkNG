Scriptname AutoSortingFrameworkNG Hidden
{Native functions of AutoSortingFrameworkNG. Profiles: Data\SKSE\Plugins\AutoSortingFrameworkNG\Profiles\<profile>\}

; Sorts the player inventory with one subprofile (<profileName>\<subProfile>.ini).
Bool Function SortProfile(String profileName, String subProfile) Native Global

; Sorts with every subprofile listed in <profileName>\config.ini, [General] SubProfiles.
Bool Function SortAll(String profileName) Native Global

; Sorts with several subprofiles, comma separated, in the given order.
Bool Function SortSubProfiles(String profileName, String csvList) Native Global
