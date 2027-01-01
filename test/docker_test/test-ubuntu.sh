#!/bin/bash

set -e
set -x

ENV_FILE=/tmp/env.sh

. ${ENV_FILE}

# setup MODULE_SRC_DIR env var
cwd=`pwd`
if [ -z "${MODULE_SRC_DIR}" ]; then
    if [ -e "$cwd/src/geos-module.cpp" ]; then
        MODULE_SRC_DIR=$cwd
    else
        MODULE_SRC_DIR=$WORKDIR/module-geos
    fi
fi
echo "export MODULE_SRC_DIR=${MODULE_SRC_DIR}" >> ${ENV_FILE}

# the decisions of the CI itself are tested before anything is built
python3 "${MODULE_SRC_DIR}/test/test_tree_tested.py"
python3 "${MODULE_SRC_DIR}/test/test_ci_environment.py"
python3 -B -W error "${MODULE_SRC_DIR}/test/docker_test/test_squash_head.py"
python3 -B -W error "${MODULE_SRC_DIR}/test/docker_test/test_tree_already_tested.py"
# without the fingerprint of the image no tested tree can be reused; such an image ends the job here
python3 "${MODULE_SRC_DIR}/test/docker_test/ci-environment.py"

echo "export QORE_UID=999" >> ${ENV_FILE}
echo "export QORE_GID=999" >> ${ENV_FILE}

. ${ENV_FILE}

export MAKE_JOBS=4

# install GEOS development library
apt-get update
apt-get install -y libgeos-dev valgrind

# build module and install
echo && echo "-- building module --"
mkdir -p ${MODULE_SRC_DIR}/build
cd ${MODULE_SRC_DIR}/build
cmake .. -DCMAKE_BUILD_TYPE=debug -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX}
make -j${MAKE_JOBS}
make install

# Verify that source-owned provider presentation catalogs match this checkout.
${MODULE_SRC_DIR}/test/docker_test/check-i18n.sh

# add Qore user and group
groupadd -o -g ${QORE_GID} qore
useradd -o -m -d /home/qore -u ${QORE_UID} -g ${QORE_GID} qore

# own everything by the qore user
chown -R qore:qore ${MODULE_SRC_DIR}

# run the tests: this checkout's user modules and this build's binary modules are first in the module path
export QORE_MODULE_DIR=${MODULE_SRC_DIR}/qlib:${MODULE_SRC_DIR}/build:${QORE_MODULE_DIR}
cd ${MODULE_SRC_DIR}
# the tests must load the modules that this job built, not the copies that the image already has
test/docker_test/check-loaded-modules.sh build gosu qore:qore
for test in test/*.qtest; do
    gosu qore:qore qore --enable-debug $test -vv
done

# ... and they still do once the tests have run
test/docker_test/check-loaded-modules.sh build gosu qore:qore

# run valgrind
for test in test/*.qtest; do
    gosu qore:qore valgrind --error-exitcode=1 --leak-check=full --suppressions=${MODULE_SRC_DIR}/test/geos.supp qore -b --enable-debug $test -vv
done
