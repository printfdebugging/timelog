# Homebrew keeps the files of Qt's QML modules as relative links into its Cellar, and Qt's deploy
# copies a link as a link, so inside the bundle each one points nowhere: the modules cannot be
# loaded, and macdeployqt fails on every plugin once for each library it copies. This puts the file
# each link stands for in its place. It runs at install time, after the QML imports are copied in
# and before macdeployqt, with `bundle` the Contents of the installed bundle and `qml` the
# directory Qt keeps its QML modules in.

# A file of a module sits at the same place under the bundle's Resources/qml as under Qt's own.
file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${bundle}/Resources/qml" "${bundle}/Resources/qml/*")
foreach(file IN LISTS files)
   set(installed "${bundle}/Resources/qml/${file}")
   if(IS_SYMLINK "${installed}")
      file(REAL_PATH "${qml}/${file}" source)
      file(REMOVE "${installed}")
      file(COPY_FILE "${source}" "${installed}")
   endif()
endforeach()

# The plugins all go into PlugIns, so the library a link stands for is found by its name alone.
file(GLOB plugins LIST_DIRECTORIES false "${bundle}/PlugIns/*.dylib")
foreach(installed IN LISTS plugins)
   if(IS_SYMLINK "${installed}")
      get_filename_component(name "${installed}" NAME)
      file(GLOB_RECURSE source FOLLOW_SYMLINKS "${qml}/${name}")
      file(REAL_PATH "${source}" source)
      file(REMOVE "${installed}")
      file(COPY_FILE "${source}" "${installed}")
   endif()
endforeach()
