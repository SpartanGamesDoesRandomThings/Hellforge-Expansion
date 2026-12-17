#pragma once
// HellForge stores downloaded gameplay mods under mods/.synced/<id>@<hash>.
static bool syncedCopy=false;
static bool followsHost(const HfSession& session){
    return session.role==HF_SESSION_JOINER && (syncedCopy || api->stats_source(owner)==HF_STATS_HOST);
}
