import os

# Init submodules. Syncing first picks up any submodule whose URL has changed in .gitmodules.
os.system("git submodule sync --recursive")
os.system("git submodule update --init --recursive")