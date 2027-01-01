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

#include "Client/Module.hpp"
#include "Modules/Login.hpp"
#include "Modules/AccessToken.hpp"

/***********************************************************************/
/*
 * We store the current AccessToken in the Whiteboard.
 * A module calls get() to obtain it. If one exists but it's
 * too close to expiration, get() simply deletes it. If no
 * access token is available, the get() simply waits for
 * one to be generated.
 * Our modules creates one whenever the token is deleted;
 * the login module will set the initial one.
 */

/***********************************************************************/

namespace AccessToken=SteamBot::Modules::AccessToken;

/***********************************************************************/

namespace
{
    class AccessTokenModule : public SteamBot::Client::Module
    {
    public:
        AccessTokenModule() =default;
        virtual ~AccessTokenModule() =default;

        virtual void run(SteamBot::Client&) override;
    };

    AccessTokenModule::Init<AccessTokenModule> init;
}

/************************************************************************/

AccessToken::Token AccessToken::get()
{
    auto waiter=SteamBot::Waiter::create();
    auto& client=SteamBot::Client::getClient();
    auto item=waiter->createWaiter<Whiteboard::Waiter<AccessToken::Token>>(client.whiteboard);
    while(true)
    {
        const auto* token=item->has();
        if (token!=nullptr)
        {
            auto validity=token->expiration-token->created;
            auto now=std::chrono::system_clock::now();
            auto age=now-token->created;
            if (age<validity*75/100)
            {
                return *token;
            }
            client.whiteboard.clear<AccessToken::Token>();
        }
        waiter->wait();
    }
}
