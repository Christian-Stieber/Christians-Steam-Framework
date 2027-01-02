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

#include <boost/exception/diagnostic_information.hpp>

#include "Client/Module.hpp"
#include "Modules/Login.hpp"
#include "Modules/AccessToken.hpp"
#include "Helpers/JSON.hpp"
#include "Helpers/Time.hpp"
#include "Modules/UnifiedMessageClient.hpp"

#include "steamdatabase/protobufs/steam/steammessages_auth.steamclient.pb.h"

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

namespace Login=SteamBot::Modules::Login::Whiteboard;
using LoginStatus=Login::LoginStatus;
using LoginRefreshToken=Login::LoginRefreshToken;
using SteamID=SteamBot::Modules::Login::Whiteboard::SteamID;

/***********************************************************************/

template <typename T>
using WaiterType=SteamBot::Whiteboard::WaiterType<T>;

/***********************************************************************/

namespace
{
    class AccessTokenModule : public SteamBot::Client::Module
    {
        SteamBot::Client *client=nullptr;

        WaiterType<LoginStatus> loginStatusItem;
        WaiterType<AccessToken::Token> accessTokenItem;

        void createAccessToken() const;

        virtual void init(SteamBot::Client&) override;
        virtual void run(SteamBot::Client&) override;

    public:
        AccessTokenModule() =default;
        virtual ~AccessTokenModule() =default;
    };

    AccessTokenModule::Init<AccessTokenModule> init;
}

/************************************************************************/

void AccessTokenModule::createAccessToken() const
{
    if (client->whiteboard.get<LoginStatus>(LoginStatus::LoggedOut)==LoginStatus::LoggedIn)
    {
        if (auto *requestToken=client->whiteboard.has<LoginRefreshToken>())
        {
            namespace UnifiedMessageClient=SteamBot::Modules::UnifiedMessageClient;
            using Type=decltype(&::Authentication::GenerateAccessTokenForApp);
            using GenerateAccessTokenForAppInfo=UnifiedMessageClient::ProtobufService::Info<Type>;

            GenerateAccessTokenForAppInfo::RequestType request;
            {
                request.set_refresh_token(*requestToken);
                request.set_steamid(client->whiteboard.get<SteamID>().getValue());
            }

            using ResultType=GenerateAccessTokenForAppInfo::ResultType;
            auto response=UnifiedMessageClient::execute<ResultType>("Authentication.GenerateAccessTokenForApp#1", std::move(request));

            if (response->has_access_token())
            {
                assert(client->whiteboard.has<AccessToken::Token>()==nullptr);
                client->whiteboard.set<AccessToken::Token>(std::move(*(response->mutable_access_token())));
            }
        }
    }
}

/************************************************************************/

void AccessTokenModule::init(SteamBot::Client& client_)
{
    client=&client_;
    loginStatusItem=waiter->createWaiter<SteamBot::Whiteboard::Waiter<LoginStatus>>(client->whiteboard);
    accessTokenItem=waiter->createWaiter<SteamBot::Whiteboard::Waiter<AccessToken::Token>>(client->whiteboard);
}

/************************************************************************/

void AccessTokenModule::run(SteamBot::Client&)
{
    bool loggedIn=false;
    while (true)
    {
        waiter->wait();

        if (loginStatusItem->isWoken())
        {
            if (auto *status=loginStatusItem->has())
            {
                loggedIn=(*status==LoginStatus::LoggedIn);
                if (!loggedIn)
                {
                    client->whiteboard.clear<AccessToken::Token>();
                }
            }
        }

        if (!accessTokenItem->has() && loggedIn)
        {
            createAccessToken();
        }
    }
}

/************************************************************************/

AccessToken::Token::Token(std::string&& token_)
    : created(std::chrono::system_clock::now()),
      token(std::move(token_))
{
    try
    {
        SteamBot::Modules::Login::ParsedToken parsed(token);
        time_t exp;
        if (SteamBot::JSON::optNumber(parsed.toJson(), "exp", exp))
        {
            expiration=std::chrono::system_clock::from_time_t(exp);
        }
    }
    catch(...)
    {
        BOOST_LOG_TRIVIAL(error) << "error while parsing access token: "
                                 << boost::current_exception_diagnostic_information();
    }
    BOOST_LOG_TRIVIAL(info) << "access token expires " << SteamBot::Time::toString(expiration);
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
