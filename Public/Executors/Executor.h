//
// Created by User on 03.11.2026.
//

#pragma once

class Executor {
public:
    virtual ~Executor() = default;

    virtual void execute() = 0;
    virtual void stop() = 0;
};