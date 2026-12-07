using UnityEngine;
using System.Net;
using System.Net.Sockets;
using System.Text;

/// <summary>
/// 歩行アニメーションの Normalized Time を監視して、
/// 踵接地・蹴り出しのタイミングで足裏振動モーターを駆動する。
///
/// モーター配置（片足4個 × 左右 = 8個）:
///   HI = 踵内側, HO = 踵外側, BB = 母趾球, LB = 小趾球
///
/// UDPパケット: "VIB,rhi,rho,rbb,rlb,lhi,lho,lbb,llb" (各0-255)
/// 振動コントローラ: ESP32 HUZZAH32 @ 192.168.11.2:8266
/// </summary>
public class VibrationTrigger : MonoBehaviour
{
    [Header("UDP Settings")]
    [SerializeField] private string vibControllerIP = "192.168.11.2";
    [SerializeField] private int port = 8266;

    [Header("振動強度 (0-255)")]
    [SerializeField] [Range(0, 255)] private int heelIntensity = 200;
    [SerializeField] [Range(0, 255)] private int toeIntensity = 200;

    [Header("振動持続時間 (秒)")]
    [SerializeField] private float vibDuration = 0.12f;

    [Header("発火位置（踵接地からのオフセット）")]
    [Tooltip("踵接地: 踵接地と同時 = 0.00")]
    [SerializeField] private float heelStrikeOffset = 0.00f;
    [Tooltip("蹴り出し: 踵接地 + 0.50 付近（対側の踵接地≒つま先離地）")]
    [SerializeField] private float toePushOffOffset = 0.50f;

    [Header("References")]
    [SerializeField] private Animator animator;
    [SerializeField] private GaitTiming gait;

    [Header("Debug")]
    [SerializeField] private bool enableVibration = true;
    [SerializeField] private bool logTriggers = true;

    private UdpClient udp;
    private IPEndPoint endpoint;
    private float lastPhase = -1f;

    // 現在の振動PWM値（8ch）
    // 順序: RHI, RHO, RBB, RLB, LHI, LHO, LBB, LLB
    private int[] currentPWM = new int[8];
    private float[] vibOffTime = new float[8];  // 各モーターの振動終了時刻

    private struct VibTriggerDef
    {
        public string name;
        public bool right;
        public System.Func<VibrationTrigger, float> getOffset;
        public int[] motorIndices;    // 発火するモーターのインデックス
        public System.Func<VibrationTrigger, int> getIntensity;
    }

    private VibTriggerDef[] triggers;

    void Start()
    {
        if (animator == null) animator = GetComponent<Animator>();
        if (gait == null) gait = GetComponent<GaitTiming>();
        if (gait == null)
            Debug.LogError("[VibrationTrigger] GaitTiming が見つかりません");

        udp = new UdpClient();
        endpoint = new IPEndPoint(IPAddress.Parse(vibControllerIP), port);

        triggers = new VibTriggerDef[]
        {
            // 右踵接地 → 右踵内側 + 右踵外側
            new VibTriggerDef { name = "R Heel Strike", right = true,
                getOffset = t => t.heelStrikeOffset,
                motorIndices = new int[] { 0, 1 },  // RHI, RHO
                getIntensity = t => t.heelIntensity },

            // 右蹴り出し → 右母趾球 + 右小趾球
            new VibTriggerDef { name = "R Toe Push-off", right = true,
                getOffset = t => t.toePushOffOffset,
                motorIndices = new int[] { 2, 3 },  // RBB, RLB
                getIntensity = t => t.toeIntensity },

            // 左踵接地 → 左踵内側 + 左踵外側
            new VibTriggerDef { name = "L Heel Strike", right = false,
                getOffset = t => t.heelStrikeOffset,
                motorIndices = new int[] { 4, 5 },  // LHI, LHO
                getIntensity = t => t.heelIntensity },

            // 左蹴り出し → 左母趾球 + 左小趾球
            new VibTriggerDef { name = "L Toe Push-off", right = false,
                getOffset = t => t.toePushOffOffset,
                motorIndices = new int[] { 6, 7 },  // LBB, LLB
                getIntensity = t => t.toeIntensity },
        };

        Debug.Log($"[VibrationTrigger] 初期化完了 → {vibControllerIP}:{port}");
    }

    float TriggerPhase(VibTriggerDef t)
    {
        float off = t.getOffset(this);
        if (gait == null) return Mathf.Repeat(off + (t.right ? 0f : 0.5f), 1f);
        return t.right ? gait.RightPhase(off) : gait.LeftPhase(off);
    }

    void Update()
    {
        if (animator == null || triggers == null) return;

        string stateName = gait != null ? gait.walkingStateName : "Walking";
        AnimatorStateInfo state = animator.GetCurrentAnimatorStateInfo(0);
        if (!state.IsName(stateName))
        {
            // 歩行停止時に振動が残っていたら全停止
            if (lastPhase >= 0f)
            {
                for (int i = 0; i < 8; i++) currentPWM[i] = 0;
                SendVibPacket();
            }
            lastPhase = -1f;
            return;
        }

        float phase = Mathf.Repeat(state.normalizedTime, 1f);

        // 振動の自動停止チェック
        bool changed = false;
        for (int i = 0; i < 8; i++)
        {
            if (currentPWM[i] > 0 && Time.time >= vibOffTime[i])
            {
                currentPWM[i] = 0;
                changed = true;
            }
        }
        if (changed) SendVibPacket();

        // 発火チェック
        if (lastPhase >= 0f)
        {
            for (int i = 0; i < triggers.Length; i++)
            {
                float target = TriggerPhase(triggers[i]);
                if (GaitTiming.Crossed(lastPhase, phase, target))
                {
                    int intensity = triggers[i].getIntensity(this);
                    if (intensity <= 0 || !enableVibration) continue;

                    foreach (int m in triggers[i].motorIndices)
                    {
                        currentPWM[m] = intensity;
                        vibOffTime[m] = Time.time + vibDuration;
                    }
                    SendVibPacket();

                    if (logTriggers)
                        Debug.Log($"[VIB] {triggers[i].name} | Phase={phase:F3} (target {target:F3}) | Intensity={intensity}");
                }
            }
        }
        lastPhase = phase;
    }

    private void SendVibPacket()
    {
        string msg = $"VIB,{currentPWM[0]},{currentPWM[1]},{currentPWM[2]},{currentPWM[3]}," +
                     $"{currentPWM[4]},{currentPWM[5]},{currentPWM[6]},{currentPWM[7]}";
        byte[] data = Encoding.UTF8.GetBytes(msg);
        udp.Send(data, data.Length, endpoint);
    }

    public void SetVibrationEnabled(bool enabled)
    {
        enableVibration = enabled;
        if (!enabled)
        {
            for (int i = 0; i < 8; i++) currentPWM[i] = 0;
            SendVibPacket();
        }
        Debug.Log($"[VibrationTrigger] Vibration {(enabled ? "ON" : "OFF")}");
    }

    void OnDestroy()
    {
        // 終了時に全モーター停止
        if (udp != null)
        {
            for (int i = 0; i < 8; i++) currentPWM[i] = 0;
            SendVibPacket();
            udp.Close();
        }
    }
}
