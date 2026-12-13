#!/usr/bin/env bash

# Find the location of this script
SOURCE=${BASH_SOURCE[0]}
while [ -L "$SOURCE" ]; do # resolve $SOURCE until the file is no longer a symlink
  DIR=$( cd -P "$( dirname "$SOURCE" )" >/dev/null 2>&1 && pwd )
  SOURCE=$(readlink "$SOURCE")
  [[ $SOURCE != /* ]] && SOURCE=$DIR/$SOURCE # if $SOURCE was a relative symlink, we need to resolve it relative to the path where the symlink file was located
done
SCRIPT_DIR=$( cd -P "$( dirname "$SOURCE" )" >/dev/null 2>&1 && pwd )
# Set the current directory to that of the script
cd $SCRIPT_DIR


if [ -z ${TIPI_DIR:-} ]; then
  echo "export TIPI_DIR to the path of your TIPI disk (for example /media/tipi/tipi_disk) to copy the FC support files to \$TIPI_DIR/FC"
  echo "A remote TIPI, for example tipi@tipi4a.local:~/tipi_disk/, is copied with scp"
elif [[ $TIPI_DIR =~ ^([^:/]+):(.*)$ ]]; then
  # TIPI_DIR looks like an scp target ([user@]host:path), copy over ssh.
  REMOTE_HOST=${BASH_REMATCH[1]}
  REMOTE_DIR=${BASH_REMATCH[2]}
  [ -z "$REMOTE_DIR" ] && REMOTE_DIR='~'
  # Trim trailing slashes so we can append /FC safely.
  while [[ $REMOTE_DIR == */ ]]; do REMOTE_DIR=${REMOTE_DIR%/}; done
  REMOTE_FC=$REMOTE_DIR/FC

  # Create the remote folders. A leading ~ has to stay unquoted for the
  # remote shell to expand it, so only the rest of the path is quoted.
  if [[ $REMOTE_FC == '~/'* ]]; then
    MKDIR_CMD="mkdir -p ~/'${REMOTE_FC#\~/}' ~/'${REMOTE_FC#\~/}/BIN'"
  else
    MKDIR_CMD="mkdir -p '$REMOTE_FC' '$REMOTE_FC/BIN'"
  fi

  if ! ssh "$REMOTE_HOST" "$MKDIR_CMD"; then
    echo "Failed to create $REMOTE_FC on $REMOTE_HOST" >&2
    exit 1
  fi

  # Copy the support files onto the TIPI where they are expected to be.
  # some functionality depends on them being in the FC folder.
  scp -rp FC/BOOT FC/LOAD FC/FCMD FC/FCMDXB "$REMOTE_HOST:$REMOTE_FC/" &&
    scp -rp FC/BIN/. "$REMOTE_HOST:$REMOTE_FC/BIN/" || exit 1
  echo "Copied FC support files to $REMOTE_HOST:$REMOTE_FC"
else
  # Copy the support files onto the TIPI where they are expected to be.
  # some functionality depends on them being in the FC folder.
  mkdir -p "$TIPI_DIR/FC/BIN"
  cp -a FC/BOOT FC/LOAD FC/FCMD FC/FCMDXB "$TIPI_DIR/FC/"
  cp -a FC/BIN/. "$TIPI_DIR/FC/BIN/"
  echo "Copied FC support files to $TIPI_DIR/FC"
fi
