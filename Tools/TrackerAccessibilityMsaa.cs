// Read-only MSAA fallback for the separately launched diagnostic worker.
// Windows' documented accessibility APIs only; no MultiCharts private calls.
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using Accessibility;

public static class McstTrackerMsaa
{
    [DllImport("oleacc.dll")]
    private static extern int AccessibleObjectFromWindow(IntPtr hwnd, uint objectId,
        ref Guid iid, [MarshalAs(UnmanagedType.Interface)] out IAccessible accessible);
    [DllImport("oleacc.dll")]
    private static extern int AccessibleChildren(IAccessible accessible, int start, int count,
        [Out, MarshalAs(UnmanagedType.LPArray, SizeParamIndex=2, ArraySubType=UnmanagedType.Struct)] object[] children,
        out int obtained);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr hwnd);
    private delegate bool EnumProc(IntPtr hwnd, IntPtr param);
    [DllImport("user32.dll")] private static extern bool EnumChildWindows(IntPtr hwnd, EnumProc proc, IntPtr param);
    [DllImport("user32.dll")] private static extern bool EnumWindows(EnumProc proc, IntPtr param);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] private static extern int GetWindowText(IntPtr hwnd, StringBuilder text, int size);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] private static extern int GetClassName(IntPtr hwnd, StringBuilder text, int size);

    public static IntPtr[] FindTrackerWindows(uint pid)
    {
        var found = new List<IntPtr>();
        var mdi = new List<IntPtr>();
        int checkedWindows = 0;
        EnumProc inspect = delegate(IntPtr h, IntPtr ignored) {
            uint owner;
            GetWindowThreadProcessId(h, out owner);
            if (owner != pid) return true;
            if (++checkedWindows > 3000) return false;
            if (!IsWindowVisible(h)) return true;
            var caption = new StringBuilder(512);
            GetWindowText(h, caption, caption.Capacity);
            string title = caption.ToString();
            if ((title.IndexOf("Order and Position Tracker", StringComparison.OrdinalIgnoreCase) >= 0 ||
                 title.IndexOf("Order & Position Tracker", StringComparison.OrdinalIgnoreCase) >= 0) &&
                 !found.Contains(h)) {
                found.Add(h);
                var cls=new StringBuilder(256);
                GetClassName(h,cls,cls.Capacity);
                if (cls.ToString().IndexOf("atl_mcmdichildframe",StringComparison.OrdinalIgnoreCase)>=0) mdi.Add(h);
            }
            return found.Count < 8;
        };
        EnumWindows(delegate(IntPtr h, IntPtr ignored) {
            uint owner;
            GetWindowThreadProcessId(h,out owner);
            if (owner != pid) return true;
            if (!inspect(h, IntPtr.Zero)) return false;
            EnumChildWindows(h, inspect, IntPtr.Zero);
            return checkedWindows <= 3000 && found.Count < 8;
        }, IntPtr.Zero);
        // Ambiguity/truncation must not select an arbitrary HWND.
        if (checkedWindows>3000 || found.Count>=8) return new IntPtr[0];
        return mdi.Count>0 ? mdi.ToArray() : found.ToArray();
    }

    public sealed class Result
    {
        public int WindowsChecked, Objects, SimpleChildren, VisibleTableRoles, RowRoles, CellRoles, ColumnHeaderRoles;
        public int Failures, Truncated, MatchingPid;
        public Dictionary<string,int> RoleCounts = new Dictionary<string,int>();
        public List<Sample> Samples = new List<Sample>();
    }
    public sealed class Sample
    {
        public int Role;
        public string NameToken, ValueToken, Path;
    }
    private static string Token(string value, byte[] key)
    {
        if (String.IsNullOrEmpty(value)) return "EMPTY";
        if (value.Length>4096) return "OVER_BUDGET";
        using (var h = new HMACSHA256(key)) return BitConverter.ToString(h.ComputeHash(Encoding.UTF8.GetBytes(value))).Replace("-", "").Substring(0,24);

    }

    private static void Count(IAccessible owner, object child, Result report, byte[] key, string path)
    {
        try {
            object v = owner.get_accRole(child);
            int role = v is int ? (int)v : -1;
            object s = owner.get_accState(child);
            int state = s is int ? (int)s : -1;
            string key = role.ToString();
            if (!report.RoleCounts.ContainsKey(key)) report.RoleCounts[key] = 0;
            report.RoleCounts[key]++;
            if (state < 0 || (state & (0x8000 | 0x10000)) != 0) return; // invisible/offscreen
            if (role == 0x18) report.VisibleTableRoles++;
            if (role == 0x1C) report.RowRoles++;
            if (role == 0x1D) report.CellRoles++;
            if (role == 0x19) report.ColumnHeaderRoles++;
            if ((role==0x19 || role==0x1C || role==0x1D) && report.Samples.Count<128) {
                Sample item=new Sample(); item.Role=role; item.Path=path;
                try { item.NameToken=Token(owner.get_accName(child),key); } catch { item.NameToken="UNKNOWN"; }
                try { item.ValueToken=Token(owner.get_accValue(child),key); } catch { item.ValueToken="UNKNOWN"; }
                report.Samples.Add(item);
            }
        } catch { report.Failures++; }
    }

    private static void Walk(IAccessible a, int depth, Result report, byte[] key, string path)
    {
        if (depth > 8 || report.Objects + report.SimpleChildren >= 1200) { report.Truncated++; return; }
        report.Objects++;
        Count(a, 0, report, key, path);
        int n;
        try { n = a.accChildCount; } catch { report.Failures++; return; }
        if (n <= 0) return;
        int take = Math.Min(128, n);
        if (take != n) report.Truncated++;
        object[] children = new object[take];
        int got;
        try {
            if (AccessibleChildren(a, 0, take, children, out got) < 0 || got < 0 || got > take) { report.Failures++; return; }
        } catch { report.Failures++; return; }
        if (got != take) report.Truncated++;
        for (int i=0; i<got; i++) {
            if (report.Objects + report.SimpleChildren >= 1200) { report.Truncated++; break; }
            IAccessible next = children[i] as IAccessible;
            if (next != null) {
                try { Walk(next, depth+1, report, key, path+"."+i); }
                finally { if (Marshal.IsComObject(next)) Marshal.ReleaseComObject(next); }
            } else if (children[i] is int) {
                report.SimpleChildren++;
                Count(a, children[i], report, key, path+"."+i);
            }
        }
    }

    public static Result Probe(IntPtr hwnd, uint pid, string sessionKey)
    {
        Result r = new Result();
        byte[] key=Convert.FromBase64String(sessionKey);
        uint actual;
        GetWindowThreadProcessId(hwnd, out actual);
        if (actual != pid || !IsWindowVisible(hwnd)) return r;
        r.MatchingPid = 1;
        List<IntPtr> windows = new List<IntPtr>();
        windows.Add(hwnd);
        EnumChildWindows(hwnd, delegate(IntPtr h, IntPtr p) {
            uint owner;
            GetWindowThreadProcessId(h, out owner);
            if (windows.Count >= 48) { r.Truncated++; return false; }
            if (owner == pid && IsWindowVisible(h)) windows.Add(h);
            return true;
        }, IntPtr.Zero);
        foreach (IntPtr h in windows) {
            if (r.Objects+r.SimpleChildren>=1200) { r.Truncated++; break; }
            uint owner;
            GetWindowThreadProcessId(h, out owner);
            if (owner!=pid || !IsWindowVisible(h)) continue;
            r.WindowsChecked++;
            Guid iid = new Guid("618736e0-3c3d-11cf-810c-00aa00389b71");
            IAccessible acc;
            // OBJID_CLIENT: not arbitrary native grid pointers.
            try {
                if (AccessibleObjectFromWindow(h, 0xFFFFFFFCu, ref iid, out acc) < 0 || acc == null) {
                    r.Failures++; continue;
                }
                try { Walk(acc, 0, r, key, r.WindowsChecked.ToString()); }
                finally { if (Marshal.IsComObject(acc)) Marshal.ReleaseComObject(acc); }
            } catch { r.Failures++; }
        }
        // Roles may be repeated across HWND roots. Never interpret these as rows.
        return r;
    }
}
