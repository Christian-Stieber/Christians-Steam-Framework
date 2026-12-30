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

#include "WebAPI/ISteamDirectory/GetCMListForConnect.hpp"
#include "Asio/Asio.hpp"
#include "WebAPI/WebAPI.hpp"
#include "Client/CallbackWaiter.hpp"

#include <boost/log/trivial.hpp>

/************************************************************************/
/*
 * Note: I don't know what do with the legacy_endpoint, dc and load fields
 * in the server items.
 * I don't know what to with the message field.
 */

/*
 * https://steamapi.xpaw.me/ISteamDirectory#GetCMListForConnect
 * https://www.iijlab.net/en/members/romain/pdf/chris_pam2024.pdf
 *
 * https://api.steampowered.com/ISteamDirectory/GetCMListForConnect/v1/?realm=steamglobal
 *
 * {
 *    "response":
 *    {
 *        "serverlist":
 *        [
 *           {
 *               "endpoint": "cmp1-fra1.steamserver.net:27022",
 *               "legacy_endpoint": "cmp1-fra1.steamserver.net:27022",
 *               "type": "websockets",
 *               "dc": "fra2",
 *               "realm": "steamglobal",
 *               "load": 21,
 *               "wtd_load": 15.562248706817627
 *           },
 *           ...
 *        ],
 *        success": true,
 *        "message":""
 *     }
 * }
 */

/************************************************************************/

typedef SteamBot::WebAPI::ISteamDirectory::GetCMListForConnect GetCMListForConnect;

/************************************************************************/

static constexpr std::chrono::minutes cacheLifetime{30};

/************************************************************************/

namespace
{
    class CMList
    {
    private:
        std::shared_ptr<const GetCMListForConnect> cache;
        std::vector<GetCMListForConnect::CallbackType> callbacks;

    private:
        CMList() =default;
        ~CMList() =delete;

    private:
        void requestData();
        void receivedData(std::unique_ptr<SteamBot::WebAPI::Query>);

        std::shared_ptr<const GetCMListForConnect> getData();

    public:
        void get(GetCMListForConnect::CallbackType);

    public:
        static CMList& get()
        {
            static CMList& instance=*new CMList;
            return instance;
        }
    };
}

/************************************************************************/

GetCMListForConnect::~GetCMListForConnect() =default;

/************************************************************************/

GetCMListForConnect::CM::CM(boost::json::object& json)
{
    for (const auto &item: json)
    {
        if (item.key()=="endpoint")
        {
            endpoint=std::move(item.value().as_string());
        }
        else if (item.key()=="legacy_endpoint")
        {
            legacy_endpoint=std::move(item.value().as_string());
        }
        else if (item.key()=="dc")
        {
            dc=std::move(item.value().as_string());
        }
        else if (item.key()=="load")
        {
            load=item.value().to_number<decltype(load)>();
        }
        else if (item.key()=="wtd_load")
        {
            wtd_load=item.value().to_number<decltype(wtd_load)>();
        }
        else if (item.key()=="type")
        {
            std::string_view value=item.value().as_string();
            if (value=="websockets")
            {
                type=Type::Websockets;
            }
            else if (value=="netfilter")
            {
                type=Type::Netfilter;
            }
            else
            {
                BOOST_LOG_TRIVIAL(error) << "Unknown type \"" << value << "\" in GetCMListForConnect";
                std::cerr << "Unknown type \"" << value << "\" in GetCMListForConnect\n";
            }
        }
        else if (item.key()=="realm")
        {
            std::string_view value=item.value().as_string();
            if (value=="steamglobal")
            {
                realm=Realm::SteamGlobal;
            }
            else
            {
                BOOST_LOG_TRIVIAL(error) << "Unknown realm \"" << value << "\" in GetCMListForConnect";
                std::cerr << "Unknown realm \"" << value << "\" in GetCMListForConnect\n";
            }
        }
        
    }
}

/************************************************************************/

GetCMListForConnect::GetCMListForConnect(boost::json::value& json)
{
    auto &response=json.at("response").as_object();
    if (response.at("success").as_bool())
    {
        auto& serverlist=response.at("serverlist").as_array();
        cms.reserve(serverlist.size());
        for (auto& item : serverlist)
        {
            const auto& cm=cms.emplace_back(item.as_object());
            if (cm.realm!=GetCMListForConnect::CM::Realm::SteamGlobal ||
                cm.type!=SteamBot::Connection::type)
            {
                cms.pop_back();
            }
        }
    }
}

/************************************************************************/

void GetCMListForConnect::get(GetCMListForConnect::CallbackType callback)
{
    CMList::get().get(std::move(callback));
}

/************************************************************************/

static bool isExpired(const GetCMListForConnect &list)
{
    const auto now=decltype(list.when)::clock::now();
    return list.when+cacheLifetime>now;
}

/************************************************************************/

static void postCallback(GetCMListForConnect::CallbackType&& callback, std::shared_ptr<const GetCMListForConnect> data)
{
    SteamBot::Asio::post("GetCMListForConnect/postCallback",
                         [callback=std::move(callback), data=std::move(data)]()
                         {
                             std::move(callback)(std::move(data));
                         });
}

/************************************************************************/

namespace
{
    template <SteamBot::Connection::Type>
    void setCmtype(SteamBot::WebAPI::Query&);

    template <> [[maybe_unused]]
    void setCmtype<SteamBot::Connection::Type::Websockets>(SteamBot::WebAPI::Query& query)
    {
        query.set("cmtype", "websockets");
    }

    template <> [[maybe_unused]]
    void setCmtype<SteamBot::Connection::Type::Netfilter>(SteamBot::WebAPI::Query& query)
    {
        query.set("cmtype", "netfilter");
    }
}

/************************************************************************/

void CMList::requestData()
{
    BOOST_LOG_TRIVIAL(info) << "requesting ISteamDirectory/GetCMListForConnect";

    static constexpr auto initiator=
        [](std::shared_ptr<SteamBot::WaiterBase> waiter) {
            auto query=std::make_unique<SteamBot::WebAPI::Query>("ISteamDirectory", "GetCMListForConnect", 1);
            setCmtype<SteamBot::Connection::type>(*query);
            return SteamBot::WebAPI::perform(std::move(waiter), std::move(query));
        };

    static constexpr auto completer=
        [](std::shared_ptr<SteamBot::WebAPI::Query::WaiterType> intermediate) {
            assert(SteamBot::Asio::isThread());
            if (auto result=intermediate->getResult())
            {
                CMList::get().receivedData(std::move(*result));
                return true;
            }
            return false;
        };

    SteamBot::CallbackWaiter::perform(std::move(initiator), std::move(completer));
}

/************************************************************************/

void CMList::receivedData(std::unique_ptr<SteamBot::WebAPI::Query> query)
{
    BOOST_LOG_TRIVIAL(info) << "received ISteamDirectory/GetCMListForConnect";
    if (query->error)
    {
        assert(false);	// ToDo
    }
    else
    {
        try
        {
            cache=std::make_shared<const GetCMListForConnect>(query->value);
        }
        catch(...)
        {
            BOOST_LOG_TRIVIAL(error) << "JSON error on GetCMListForConnect response";
            if (!cache)
            {
                cache=std::make_shared<const GetCMListForConnect>();
            }
        }

        while (!callbacks.empty())
        {
            postCallback(std::move(callbacks.back()), cache);
            callbacks.pop_back();
        }
    }
}

/************************************************************************/

void CMList::get(GetCMListForConnect::CallbackType callback)
{
    assert(SteamBot::Asio::isThread());

    if (cache && !isExpired(*cache))
    {
        // note: if we have callbacks stored, it means we're currently retrieving the data
        if (callbacks.empty())
        {
            return postCallback(std::move(callback), cache);
        }
    }

    callbacks.emplace_back(std::move(callback));
    if (callbacks.size()==1)
    {
        requestData();
    }
}
