/*
 * This file is part of "Christians-Steam-Framework"
 * Copyright (C) 2023- Christian Stieber
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 3, or (at
 * your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file LICENSE.  If not see
 * <http://www.gnu.org/licenses/>.
 */

#include "Connection/Base.hpp"

/************************************************************************/

typedef SteamBot::Connection::Base Base;

/************************************************************************/

Base::Base() =default;
Base::~Base() =default;

/************************************************************************/
/*
 * "host" is a full "address:port" specification
 */

void Base::connect(std::string_view host)
{
    return connect(Endpoint(host));
}

void Base::connect(const Endpoint&)
{
    assert(false);
}
