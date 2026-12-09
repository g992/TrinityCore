/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// This is where scripts' loading functions should be declared:
void AddSC_zone_exiles_reach();
void AddSC_northgate_exiles_reach_progression();
void AddSC_exiles_reach_repair();
void AddSC_northgate_exiles_reach_classes();

// Darkmaul Citadel
void AddSC_instance_darkmaul_citadel();
void AddSC_boss_tunk();
void AddSC_boss_northgate_gorgroth();

// The name of this function should match:
// void Add${NameOfDirectory}Scripts()
void AddExilesReachScripts()
{
    AddSC_zone_exiles_reach();
    AddSC_northgate_exiles_reach_progression();
    AddSC_exiles_reach_repair();
    AddSC_northgate_exiles_reach_classes();

    // Darkmaul Citadel
    AddSC_instance_darkmaul_citadel();
    AddSC_boss_tunk();
    AddSC_boss_northgate_gorgroth();
}
