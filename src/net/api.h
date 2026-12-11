#pragma once
#include "httpparse.h"
#include "core/controller.h"

using NowMsFn = uint32_t (*)();

//call once at startup 
void apiInit(Controller& ctrl, NowMsFn nowMs);

void apiHandle(const HttpRequest& req, HttpResponse& res);