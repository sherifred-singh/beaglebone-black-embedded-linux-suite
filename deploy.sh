#!/bin/bash
# ==============================================================================
# Script:  deploy.sh
# Purpose: Deploys compiled binaries to BeagleBone Black target over SSH
# Author:  S. Sherifred Singh
# Date:    2026-11-18
# ==============================================================================

TARGET_IP="${1:-192.168.7.2}"
TARGET_USER="${2:-debian}"
DEST_DIR="/home/${TARGET_USER}/bbb_projects"

echo "============================================================"
echo "  Deploying BeagleBone Black Suite to: ${TARGET_USER}@${TARGET_IP}"
echo "============================================================"

# Ensure destination directory exists on board
ssh "${TARGET_USER}@${TARGET_IP}" "mkdir -p ${DEST_DIR}"

# Sync projects
rsync -avz --exclude='.git' --exclude='*.o' --exclude='.*.cmd' \
    ./ "${TARGET_USER}@${TARGET_IP}:${DEST_DIR}/"

echo "[SUCCESS] Deployment complete! SSH into board: ssh ${TARGET_USER}@${TARGET_IP}"
