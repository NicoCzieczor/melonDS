// PokéHub Emu – Gegenprobe für Gen-5- und Gen-6-Spielstände (S2/W2 Phase 3, ORAS Phase 3). Liest eine Schwarz-2-/
// Weiß-2-.sav oder eine Omega-Rubin-/Alpha-Saphir-„main“ mit PKHeX.Core und schreibt dieselben Felder als JSON, die
// `nuzlocke_check … sav` aus unserem Kern schreibt. Vergleich: tools/pokehub/check-save5.mjs (beide Spiele).
// Nur Werkzeug, nicht Teil der App.
//
//   pkhex-dump dump <datei> <aus.json>
//   pkhex-dump random <vorlage> <neu> <aus.json> <seed>
//       Vorlage mit Zufalls-Pokémon füllen (Team 6, alle Boxen teils, Pension), Boxnamen, Trainer – mit PKHeX
//       speichern (Prüfsummen), neu laden und ausgeben. Die Werte müssen nicht glaubhaft sein, nur beide Leser müssen
//       dieselben Bytes gleich verstehen.

using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;
using System.Text.Json.Nodes;
using PKHeX.Core;

internal static class Program
{
    private static int Main(string[] args)
    {
        try
        {
            if (args.Length == 3 && args[0] == "dump")
            {
                Write(args[2], Dump(Load(args[1])));
                return 0;
            }
            if (args.Length == 5 && args[0] == "random")
            {
                var sav = Load(args[1]);
                Randomize(sav, new Random(int.Parse(args[4])));
                File.WriteAllBytes(args[2], sav.Write().ToArray());
                Write(args[3], Dump(Load(args[2])));
                return 0;
            }
            Console.Error.WriteLine("pkhex-dump dump <datei.sav> <aus.json> | random <vorlage.sav> <neu.sav> <aus.json> <seed>");
            return 2;
        }
        catch (Exception e)
        {
            Console.Error.WriteLine(e);
            return 1;
        }
    }

    private static SaveFile Load(string path)
    {
        var sav = SaveUtil.GetSaveFile(path) ?? throw new InvalidOperationException("kein Spielstand: " + path);
        return sav is SAV5B2W2 or SAV6AO ? sav
            : throw new InvalidOperationException("kein S2/W2- oder ORAS-Spielstand: " + sav.GetType().Name);
    }

    private static void Write(string path, JsonNode node)
    {
        var opt = new JsonSerializerOptions { WriteIndented = true, Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping };
        File.WriteAllText(path, node.ToJsonString(opt), new UTF8Encoding(false));
    }

    private static JsonArray Arr(params int[] v)
    {
        var a = new JsonArray();
        foreach (var x in v) a.Add(x);
        return a;
    }

    private static JsonObject Mon(PKM p, bool party)
    {
        var moves = new JsonArray();
        var pp = new JsonArray();
        var ups = new JsonArray();
        int[] mv = [p.Move1, p.Move2, p.Move3, p.Move4];
        int[] mpp = [p.Move1_PP, p.Move2_PP, p.Move3_PP, p.Move4_PP];
        int[] mup = [p.Move1_PPUps, p.Move2_PPUps, p.Move3_PPUps, p.Move4_PPUps];
        for (int k = 0; k < 4; k++)
        {
            if (mv[k] == 0) continue;
            moves.Add(mv[k]);
            pp.Add(mpp[k]);
            ups.Add(mup[k]);
        }
        var o = new JsonObject
        {
            ["key"] = $"{p.PID:x}-{p.TID16}-{p.SID16}",
            ["pid"] = p.PID,
            ["species"] = (int)p.Species,
            ["form"] = (int)p.Form,
            ["item"] = p.HeldItem,
            ["tid"] = (int)p.TID16,
            ["sid"] = (int)p.SID16,
            ["exp"] = p.EXP,
            // Gen 6: Freundschaft beim aktuellen Besitzer (Originaltrainer oder Halter nach Tausch)
            ["friendship"] = p is PK6 ? (int)p.CurrentFriendship : (int)p.OriginalTrainerFriendship,
            ["ability"] = p.Ability,
            ["hiddenAbility"] = p is PK5 p5 ? p5.HiddenAbility : p.AbilityNumber == 4,
            ["language"] = p.Language,
            ["ev"] = Arr(p.EV_HP, p.EV_ATK, p.EV_DEF, p.EV_SPE, p.EV_SPA, p.EV_SPD),
            ["iv"] = Arr(p.IV_HP, p.IV_ATK, p.IV_DEF, p.IV_SPE, p.IV_SPA, p.IV_SPD),
            ["moves"] = moves,
            ["pp"] = pp,
            ["ppUps"] = ups,
            ["egg"] = p.IsEgg,
            ["nicknamed"] = p.IsNicknamed,
            ["fateful"] = p.FatefulEncounter,
            ["gender"] = (int)p.Gender,
            ["nickname"] = p.Nickname,
            ["version"] = (int)p.Version,
            ["otName"] = p.OriginalTrainerName,
            ["otGender"] = (int)p.OriginalTrainerGender,
            ["eggDate"] = Arr(p.EggYear, p.EggMonth, p.EggDay),
            ["metDate"] = Arr(p.MetYear, p.MetMonth, p.MetDay),
            ["eggLocation"] = (int)p.EggLocation,
            ["metLocation"] = (int)p.MetLocation,
            ["metLevel"] = (int)p.MetLevel,
            ["pokerus"] = p is PK6 p6 ? (int)p6.PokerusState : (int)((PK5)p).PokerusState,
            ["ball"] = (int)p.Ball,
            ["nature"] = (int)p.Nature,
            ["shiny"] = p.IsShiny,
            ["hpType"] = p.HPType,
            ["inParty"] = party,
        };
        if (party)
        {
            o["level"] = (int)p.Stat_Level;
            o["status"] = p.Status_Condition;
            o["hp"] = p.Stat_HPCurrent;
            o["stats"] = Arr(p.Stat_HPMax, p.Stat_ATK, p.Stat_DEF, p.Stat_SPE, p.Stat_SPA, p.Stat_SPD);
        }
        else
        {
            var s = p.GetStats(p.PersonalInfo);
            o["level"] = (int)p.CurrentLevel;
            o["hp"] = (int)s[0];
            o["stats"] = Arr(s[0], s[1], s[2], s[3], s[4], s[5]);
        }
        return o;
    }

    // Pension: S2/W2 zwei Plätze, ORAS zwei Pensionen à zwei Plätze (Reihenfolge wie unser Kern: Pension 1 Platz 1, 2, …)
    private static IEnumerable<(IDaycareStorage store, IDaycareExperience exp, int slot)> DaycareSlots(SaveFile s)
    {
        if (s is SAV5B2W2 b)
            for (int i = 0; i < 2; i++) yield return (b, b, i);
        if (s is SAV6AO a)
            for (int c = 0; c < a.DaycareCount; c++)
                for (int i = 0; i < 2; i++) yield return (a[c], (IDaycareExperience)a[c], i);
    }

    private static PKM StoredMon(SaveFile s, ReadOnlyMemory<byte> data)
        => s is SAV6AO ? new PK6(data.ToArray()) : new PK5(data.ToArray());

    private static JsonObject Dump(SaveFile s)
    {
        var party = new JsonArray();
        for (int i = 0; i < s.PartyCount; i++)
            party.Add(Mon(s.GetPartySlotAtIndex(i), true));
        var boxes = new JsonArray();
        var names = (IBoxDetailName)s;
        var walls = (IBoxDetailWallpaper)s;
        for (int b = 0; b < s.BoxCount; b++)
        {
            var mons = new JsonArray();
            for (int sl = 0; sl < 30; sl++)
            {
                var pk = s.GetBoxSlotAtIndex(b, sl);
                mons.Add(pk.Species == 0 ? null : Mon(pk, false));
            }
            boxes.Add(new JsonObject { ["name"] = names.GetBoxName(b), ["wallpaper"] = walls.GetBoxWallpaper(b), ["mons"] = mons });
        }
        var daycare = new JsonArray();
        foreach (var (store, exp, i) in DaycareSlots(s))
        {
            if (!store.IsDaycareOccupied(i)) continue;
            daycare.Add(new JsonObject { ["mon"] = Mon(StoredMon(s, store.GetDaycareSlot(i)), false), ["gainedExp"] = exp.GetDaycareEXP(i) });
        }
        return new JsonObject
        {
            ["format"] = "pkhex",
            ["game"] = s is SAV6AO ? "oras" : "b2w2",
            ["version"] = (int)s.Version,
            ["checksumsValid"] = s.ChecksumsValid,
            ["trainer"] = new JsonObject
            {
                ["name"] = s.OT,
                ["tid"] = (int)s.TID16,
                ["sid"] = (int)s.SID16,
                ["gender"] = (int)s.Gender,
                ["language"] = s.Language,
                ["money"] = s.Money,
                ["badgeBits"] = s is SAV6AO a ? a.Badges : ((SAV5B2W2)s).Misc.Badges,
                ["playTime"] = Arr(s.PlayedHours, s.PlayedMinutes, s.PlayedSeconds),
                ["rival"] = s is SAV5B2W2 bw ? bw.RivalName : "",
            },
            ["currentBox"] = s.CurrentBox,
            ["party"] = party,
            ["boxes"] = boxes,
            ["daycare"] = daycare,
        };
    }

    // --- Zufall ---

    private const string Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzÄÖÜäöüßéÉèàç0123456789 .,-'!?♂♀&";

    private static string Name(Random r, int max)
    {
        var sb = new StringBuilder();
        int n = r.Next(1, max + 1);
        for (int i = 0; i < n; i++) sb.Append(Alphabet[r.Next(Alphabet.Length)]);
        return sb.ToString();
    }

    private static int Location5(Random r) => r.Next(6) switch
    {
        0 => 0,
        1 => r.Next(1, 154),
        2 => r.Next(30001, 30016),
        3 => r.Next(40001, 40110),
        4 => r.Next(60001, 60005),
        _ => r.Next(65536),
    };

    private static readonly ushort[] FormSpecies = Enumerable.Range(1, 649)
        .Where(s => PersonalTable.B2W2[s].FormCount > 1).Select(s => (ushort)s).ToArray();

    private static PK5 RandomMon(Random r, bool party)
    {
        var p = new PK5();
        p.Species = (ushort)r.Next(1, 650);
        if (r.Next(4) == 0) // jedes vierte: eine Art mit Formen (Werte je Form prüfen)
            p.Species = FormSpecies[r.Next(FormSpecies.Length)];
        var pi = PersonalTable.B2W2[p.Species];
        p.Form = (byte)(pi.FormCount > 1 && r.Next(2) == 0 ? r.Next(pi.FormCount) : 0);
        p.PID = (uint)r.NextInt64(0, 1L << 32);
        p.TID16 = (ushort)r.Next(65536);
        p.SID16 = (ushort)r.Next(65536);
        if (r.Next(8) == 0) // Shiny erzwingen: oberes PID-Wort passend zum unteren
            p.PID = (uint)((((p.TID16 ^ p.SID16 ^ (int)(p.PID & 0xFFFF)) ^ r.Next(8)) << 16) | (int)(p.PID & 0xFFFF));
        p.HeldItem = r.Next(0, 639);
        p.EXP = (uint)r.Next(0, (int)Experience.GetEXP(100, pi.EXPGrowth) + 1);
        p.OriginalTrainerFriendship = (byte)r.Next(256);
        p.Ability = r.Next(1, 165);
        p.HiddenAbility = r.Next(2) == 0;
        p.Language = r.Next(1, 9);
        p.EV_HP = r.Next(256); p.EV_ATK = r.Next(256); p.EV_DEF = r.Next(256);
        p.EV_SPE = r.Next(256); p.EV_SPA = r.Next(256); p.EV_SPD = r.Next(256);
        p.IV_HP = r.Next(32); p.IV_ATK = r.Next(32); p.IV_DEF = r.Next(32);
        p.IV_SPE = r.Next(32); p.IV_SPA = r.Next(32); p.IV_SPD = r.Next(32);
        int Mv() => r.Next(4) == 0 ? 0 : r.Next(1, 560);
        p.Move1 = (ushort)r.Next(1, 560); p.Move2 = (ushort)Mv(); p.Move3 = (ushort)Mv(); p.Move4 = (ushort)Mv();
        p.Move1_PP = r.Next(65); p.Move2_PP = r.Next(65); p.Move3_PP = r.Next(65); p.Move4_PP = r.Next(65);
        p.Move1_PPUps = r.Next(4); p.Move2_PPUps = r.Next(4); p.Move3_PPUps = r.Next(4); p.Move4_PPUps = r.Next(4);
        p.FatefulEncounter = r.Next(5) == 0;
        p.Gender = (byte)r.Next(3);
        p.Nature = (Nature)r.Next(25);
        p.Version = (GameVersion)new[] { 7, 8, 10, 11, 12, 20, 21, 22, 23 }[r.Next(9)];
        p.Nickname = Name(r, 10);
        p.OriginalTrainerName = Name(r, 7);
        p.OriginalTrainerGender = (byte)r.Next(2);
        if (r.Next(3) == 0) { p.EggYear = (byte)r.Next(1, 100); p.EggMonth = (byte)r.Next(1, 13); p.EggDay = (byte)r.Next(1, 29); }
        if (r.Next(6) != 0) { p.MetYear = (byte)r.Next(1, 100); p.MetMonth = (byte)r.Next(1, 13); p.MetDay = (byte)r.Next(1, 29); }
        p.EggLocation = (ushort)(r.Next(3) == 0 ? Location5(r) : 0);
        p.MetLocation = (ushort)Location5(r);
        p.MetLevel = (byte)r.Next(0, 101);
        p.PokerusState = (byte)r.Next(256);
        p.Ball = (byte)r.Next(0, 26);
        p.IsNicknamed = r.Next(2) == 0;
        p.IsEgg = r.Next(12) == 0;
        if (party)
        {
            p.Stat_Level = (byte)r.Next(1, 101);
            p.Stat_HPMax = r.Next(1, 1000);
            p.Stat_HPCurrent = r.Next(0, p.Stat_HPMax + 1);
            p.Stat_ATK = r.Next(1, 1000); p.Stat_DEF = r.Next(1, 1000); p.Stat_SPE = r.Next(1, 1000);
            p.Stat_SPA = r.Next(1, 1000); p.Stat_SPD = r.Next(1, 1000);
            p.Status_Condition = r.Next(4) == 0 ? r.Next(1, 256) : 0;
        }
        p.RefreshChecksum();
        return p;
    }

    private static void Randomize(SaveFile sav, Random r)
    {
        if (sav is SAV6AO ao)
        {
            Randomize6(ao, r);
            return;
        }
        var s = (SAV5B2W2)sav;
        s.OT = Name(r, 7);
        s.TID16 = (ushort)r.Next(65536);
        s.SID16 = (ushort)r.Next(65536);
        s.Gender = (byte)r.Next(2);
        s.Money = (uint)r.Next(0, 10_000_000);
        s.Misc.Badges = r.Next(256);
        s.PlayedHours = r.Next(1000);
        s.PlayedMinutes = r.Next(60);
        s.PlayedSeconds = r.Next(60);
        s.RivalName = Name(r, 7);
        s.CurrentBox = r.Next(24);

        var data = s.Data;
        data[0x18E00 + 4] = 6; // Team-Anzahl (PKHeX: Data[Party + 4])
        for (int i = 0; i < 6; i++)
            RandomMon(r, true).WriteEncryptedDataParty(data[s.GetPartyOffset(i)..]);
        for (int b = 0; b < 24; b++)
        {
            s.SetBoxName(b, Name(r, 8));
            s.SetBoxWallpaper(b, r.Next(24));
            for (int sl = 0; sl < 30; sl++)
            {
                var at = data.Slice(s.GetBoxSlotOffset(b, sl), 136);
                if (r.Next(3) == 0) at.Clear();
                else RandomMon(r, false).WriteEncryptedDataStored(at);
            }
        }
        for (int i = 0; i < 2; i++)
        {
            bool used = r.Next(4) != 0;
            s.SetDaycareOccupied(i, used);
            if (!used) continue;
            RandomMon(r, true).WriteEncryptedDataParty(s.GetDaycareSlot(i).Span);
            s.SetDaycareEXP(i, (uint)r.Next(0, 100_000));
        }
    }

    // --- Zufall Gen 6 (ORAS) ---

    private static int Location6(Random r) => r.Next(6) switch
    {
        0 => 0,
        1 => r.Next(1, 355),
        2 => r.Next(30001, 30011),
        3 => r.Next(40001, 40079),
        4 => r.Next(60001, 60004),
        _ => r.Next(65536),
    };

    private static readonly ushort[] FormSpecies6 = Enumerable.Range(1, 721)
        .Where(s => PersonalTable.AO[s].FormCount > 1).Select(s => (ushort)s).ToArray();

    private static PK6 RandomMon6(Random r, bool party)
    {
        var p = new PK6();
        p.Species = (ushort)r.Next(1, 722);
        if (r.Next(4) == 0)
            p.Species = FormSpecies6[r.Next(FormSpecies6.Length)];
        var pi = PersonalTable.AO[p.Species];
        p.Form = (byte)(pi.FormCount > 1 && r.Next(2) == 0 ? r.Next(pi.FormCount) : 0);
        p.EncryptionConstant = (uint)r.NextInt64(0, 1L << 32);
        p.PID = (uint)r.NextInt64(0, 1L << 32);
        p.TID16 = (ushort)r.Next(65536);
        p.SID16 = (ushort)r.Next(65536);
        if (r.Next(8) == 0) // Shiny erzwingen (Gen 6: XOR < 16)
            p.PID = (uint)((((p.TID16 ^ p.SID16 ^ (int)(p.PID & 0xFFFF)) ^ r.Next(16)) << 16) | (int)(p.PID & 0xFFFF));
        p.HeldItem = r.Next(0, 776);
        p.EXP = (uint)r.Next(0, (int)Experience.GetEXP(100, pi.EXPGrowth) + 1);
        p.OriginalTrainerFriendship = (byte)r.Next(256);
        p.HandlingTrainerFriendship = (byte)r.Next(256);
        p.CurrentHandler = (byte)r.Next(2);
        p.Ability = r.Next(1, 192);
        p.AbilityNumber = new[] { 1, 2, 4 }[r.Next(3)];
        p.Language = r.Next(1, 9);
        p.EV_HP = r.Next(256); p.EV_ATK = r.Next(256); p.EV_DEF = r.Next(256);
        p.EV_SPE = r.Next(256); p.EV_SPA = r.Next(256); p.EV_SPD = r.Next(256);
        p.IV_HP = r.Next(32); p.IV_ATK = r.Next(32); p.IV_DEF = r.Next(32);
        p.IV_SPE = r.Next(32); p.IV_SPA = r.Next(32); p.IV_SPD = r.Next(32);
        int Mv() => r.Next(4) == 0 ? 0 : r.Next(1, 622);
        p.Move1 = (ushort)r.Next(1, 622); p.Move2 = (ushort)Mv(); p.Move3 = (ushort)Mv(); p.Move4 = (ushort)Mv();
        p.Move1_PP = r.Next(65); p.Move2_PP = r.Next(65); p.Move3_PP = r.Next(65); p.Move4_PP = r.Next(65);
        p.Move1_PPUps = r.Next(4); p.Move2_PPUps = r.Next(4); p.Move3_PPUps = r.Next(4); p.Move4_PPUps = r.Next(4);
        p.FatefulEncounter = r.Next(5) == 0;
        p.Gender = (byte)r.Next(3);
        p.Nature = (Nature)r.Next(25);
        p.Version = (GameVersion)new[] { 24, 25, 26, 27, 7, 8, 10, 11, 12, 20, 21, 22, 23 }[r.Next(13)];
        p.Nickname = Name(r, 12);
        p.OriginalTrainerName = Name(r, 12);
        p.OriginalTrainerGender = (byte)r.Next(2);
        if (r.Next(3) == 0) { p.EggYear = (byte)r.Next(1, 100); p.EggMonth = (byte)r.Next(1, 13); p.EggDay = (byte)r.Next(1, 29); }
        if (r.Next(6) != 0) { p.MetYear = (byte)r.Next(1, 100); p.MetMonth = (byte)r.Next(1, 13); p.MetDay = (byte)r.Next(1, 29); }
        p.EggLocation = (ushort)(r.Next(3) == 0 ? Location6(r) : 0);
        p.MetLocation = (ushort)Location6(r);
        p.MetLevel = (byte)r.Next(0, 101);
        p.PokerusState = (byte)r.Next(256);
        p.Ball = (byte)r.Next(0, 26);
        p.IsNicknamed = r.Next(2) == 0;
        p.IsEgg = r.Next(12) == 0;
        if (party)
        {
            p.Stat_Level = (byte)r.Next(1, 101);
            p.Stat_HPMax = r.Next(1, 1000);
            p.Stat_HPCurrent = r.Next(0, p.Stat_HPMax + 1);
            p.Stat_ATK = r.Next(1, 1000); p.Stat_DEF = r.Next(1, 1000); p.Stat_SPE = r.Next(1, 1000);
            p.Stat_SPA = r.Next(1, 1000); p.Stat_SPD = r.Next(1, 1000);
            p.Status_Condition = r.Next(4) == 0 ? r.Next(1, 256) : 0;
        }
        p.RefreshChecksum();
        return p;
    }

    private static void Randomize6(SAV6AO s, Random r)
    {
        s.OT = Name(r, 12);
        s.TID16 = (ushort)r.Next(65536);
        s.SID16 = (ushort)r.Next(65536);
        s.Gender = (byte)r.Next(2);
        s.Money = (uint)r.Next(0, 10_000_000);
        s.Badges = r.Next(256);
        s.PlayedHours = r.Next(1000);
        s.PlayedMinutes = r.Next(60);
        s.PlayedSeconds = r.Next(60);
        s.CurrentBox = r.Next(31);

        var data = s.Data;
        data[0x14200 + 6 * 260] = 6; // Team-Anzahl (PKHeX: Data[Party + 6 * SIZE_PARTY])
        for (int i = 0; i < 6; i++)
            RandomMon6(r, true).WriteEncryptedDataParty(data[s.GetPartyOffset(i)..]);
        for (int b = 0; b < 31; b++)
        {
            s.SetBoxName(b, Name(r, 16));
            s.SetBoxWallpaper(b, r.Next(24));
            for (int sl = 0; sl < 30; sl++)
            {
                var at = data.Slice(s.GetBoxSlotOffset(b, sl), 232);
                if (r.Next(3) == 0) at.Clear();
                else RandomMon6(r, false).WriteEncryptedDataStored(at);
            }
        }
        foreach (var (store, exp, i) in DaycareSlots(s))
        {
            bool used = r.Next(4) != 0;
            store.SetDaycareOccupied(i, used);
            if (!used) continue;
            RandomMon6(r, false).WriteEncryptedDataStored(store.GetDaycareSlot(i).Span);
            exp.SetDaycareEXP(i, (uint)r.Next(0, 100_000));
        }
    }
}
