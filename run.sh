
#!/bin/bash

unset LD_LIBRARY_PATH
unset LD_PRELOAD
unset GIO_EXTRA_MODULES
unset GTK_PATH
unset GTK_MODULES

./streaming_catalog "${1:-data/imdb_clean.csv}"
