/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_SYSTEM_H
#define CMICT_MEDIAKIT_SYSTEM_H

#include <string>

class System {
public:
    static std::string execute(const std::string &cmd);
    static void startDaemon(bool &kill_parent_if_failed);
    static void systemSetup();
};

#endif //CMICT_MEDIAKIT_SYSTEM_H
