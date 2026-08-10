using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;

public class lzy_GameManager : MonoBehaviour
{
    public lzy_Pillar[] lzy_pillars;
    public GameObject[] lzy_diskPrefabs;
    public Text lzy_winText;
    public Text lzy_stepText;
    public Button lzy_resetButton;
    public AudioClip lzy_moveClip;
    public AudioClip lzy_winClip;
    public float lzy_diskHeight = 0.18f;
    public float lzy_moveHeight = 3.2f;
    public float lzy_moveSpeed = 5f;
    public float lzy_dropRadius = 1.2f;

    private readonly List<lzy_Disk>[] pillarDisks = new List<lzy_Disk>[3];
    private lzy_Disk selectedDisk;
    private int selectedPillarIndex = -1;
    private int stepCount;
    private bool isMoving;
    private bool isWin;
    private AudioSource audioSource;
    private Vector3 dragOffset;

    private void Start()
    {
        InitCollections();
        AutoFindReferences();
        EnsureResetButton();
        EnsureAudio();
        ResetGame();
    }

    public void SelectDisk(lzy_Disk disk)
    {
        if (disk == null || isMoving || isWin)
        {
            return;
        }

        int pillarIndex = FindDiskPillar(disk);
        if (pillarIndex < 0 || GetTopDisk(pillarIndex) != disk)
        {
            return;
        }

        SelectTopDisk(pillarIndex);
    }

    public void SelectPillar(int pillarIndex)
    {
        if (isMoving || isWin || pillarIndex < 0 || pillarIndex >= pillarDisks.Length)
        {
            return;
        }

        if (selectedDisk == null)
        {
            SelectTopDisk(pillarIndex);
            return;
        }

        if (pillarIndex == selectedPillarIndex)
        {
            ClearSelection();
            return;
        }

        TryMoveSelectedDisk(pillarIndex);
    }

    public bool PrepareDiskDrag(lzy_Disk disk, Vector3 mousePosition)
    {
        if (disk == null || isMoving || isWin)
        {
            return false;
        }

        int pillarIndex = FindDiskPillar(disk);
        if (pillarIndex < 0 || GetTopDisk(pillarIndex) != disk)
        {
            return false;
        }

        ClearSelection();
        selectedDisk = disk;
        selectedPillarIndex = pillarIndex;
        selectedDisk.SetSelected(true);

        Vector3 diskDragPosition = new Vector3(disk.transform.position.x, lzy_moveHeight, disk.transform.position.z);
        Vector3 mouseDragPosition = GetMousePointOnPlane(mousePosition, lzy_moveHeight, diskDragPosition);
        dragOffset = diskDragPosition - mouseDragPosition;
        return true;
    }

    public void DragDisk(lzy_Disk disk, Vector3 mousePosition)
    {
        if (disk == null || disk != selectedDisk || isMoving || isWin)
        {
            return;
        }

        disk.transform.position = GetMousePointOnPlane(mousePosition, lzy_moveHeight, disk.transform.position) + dragOffset;
    }

    public void FinishDiskDrag(lzy_Disk disk)
    {
        if (disk == null || disk != selectedDisk || isMoving || isWin)
        {
            return;
        }

        int targetPillarIndex = FindNearestPillar(disk.transform.position);
        if (targetPillarIndex < 0 || targetPillarIndex == selectedPillarIndex)
        {
            ReturnSelectedDisk();
            return;
        }

        if (!TryMoveSelectedDisk(targetPillarIndex))
        {
            ReturnSelectedDisk();
        }
    }

    public void ResetGame()
    {
        StopAllCoroutines();
        isMoving = false;
        isWin = false;
        stepCount = 0;
        ClearSelection();
        InitCollections();
        ClearExistingDisks();
        CreateInitialDisks();
        UpdateUI();
    }

    private void InitCollections()
    {
        for (int i = 0; i < pillarDisks.Length; i++)
        {
            if (pillarDisks[i] == null)
            {
                pillarDisks[i] = new List<lzy_Disk>();
            }
            else
            {
                pillarDisks[i].Clear();
            }
        }
    }

    private void AutoFindReferences()
    {
        if (lzy_pillars == null || lzy_pillars.Length != 3)
        {
            lzy_pillars = new lzy_Pillar[3];
        }

        FillPillar(0, "Left");
        FillPillar(1, "Mid");
        FillPillar(2, "Right");

        if (lzy_diskPrefabs == null || lzy_diskPrefabs.Length != 3)
        {
            lzy_diskPrefabs = new GameObject[3];
        }

        FillDiskPrefab(0, "lzy_Disk_1");
        FillDiskPrefab(1, "lzy_Disk_2");
        FillDiskPrefab(2, "lzy_Disk_3");

        if (lzy_winText == null)
        {
            GameObject winObject = GameObject.Find("WinText");
            if (winObject != null)
            {
                lzy_winText = winObject.GetComponent<Text>();
            }
        }

        if (lzy_stepText == null)
        {
            GameObject stepObject = GameObject.Find("StepText");
            if (stepObject != null)
            {
                lzy_stepText = stepObject.GetComponent<Text>();
            }
        }

        if (lzy_resetButton == null)
        {
            GameObject resetObject = GameObject.Find("ResetButton");
            if (resetObject != null)
            {
                lzy_resetButton = resetObject.GetComponent<Button>();
            }
        }
    }

    private void EnsureResetButton()
    {
        if (lzy_resetButton == null)
        {
            Canvas canvas = FindObjectOfType<Canvas>();
            if (canvas != null)
            {
                lzy_resetButton = CreateResetButton(canvas.transform);
            }
        }

        if (lzy_resetButton != null)
        {
            lzy_resetButton.onClick.RemoveListener(ResetGame);
            lzy_resetButton.onClick.AddListener(ResetGame);
        }
    }

    private void EnsureAudio()
    {
        audioSource = GetComponent<AudioSource>();
        if (audioSource == null)
        {
            audioSource = gameObject.AddComponent<AudioSource>();
        }

        audioSource.playOnAwake = false;
        audioSource.spatialBlend = 0f;

        if (lzy_moveClip == null)
        {
            lzy_moveClip = CreateToneClip("MoveTone", 660f, 0.09f, 0.35f);
        }

        if (lzy_winClip == null)
        {
            lzy_winClip = CreateWinClip();
        }
    }

    private Button CreateResetButton(Transform parent)
    {
        GameObject buttonObject = new GameObject("ResetButton", typeof(RectTransform), typeof(Image), typeof(Button));
        buttonObject.transform.SetParent(parent, false);

        RectTransform rectTransform = buttonObject.GetComponent<RectTransform>();
        rectTransform.anchorMin = new Vector2(0f, 1f);
        rectTransform.anchorMax = new Vector2(0f, 1f);
        rectTransform.pivot = new Vector2(0f, 1f);
        rectTransform.anchoredPosition = new Vector2(20f, -70f);
        rectTransform.sizeDelta = new Vector2(120f, 38f);

        Image image = buttonObject.GetComponent<Image>();
        image.color = new Color(0.18f, 0.32f, 0.65f, 0.9f);

        GameObject textObject = new GameObject("Text", typeof(RectTransform), typeof(Text));
        textObject.transform.SetParent(buttonObject.transform, false);

        RectTransform textTransform = textObject.GetComponent<RectTransform>();
        textTransform.anchorMin = Vector2.zero;
        textTransform.anchorMax = Vector2.one;
        textTransform.offsetMin = Vector2.zero;
        textTransform.offsetMax = Vector2.zero;

        Text text = textObject.GetComponent<Text>();
        text.text = "Reset";
        text.font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
        text.fontSize = 22;
        text.alignment = TextAnchor.MiddleCenter;
        text.color = Color.white;

        return buttonObject.GetComponent<Button>();
    }

    private void FillPillar(int index, string nameKey)
    {
        if (lzy_pillars[index] != null)
        {
            lzy_pillars[index].pillarIndex = index;
            return;
        }

        lzy_Pillar[] allPillars = FindObjectsOfType<lzy_Pillar>();
        foreach (lzy_Pillar pillar in allPillars)
        {
            if (pillar.name.Contains(nameKey))
            {
                pillar.pillarIndex = index;
                lzy_pillars[index] = pillar;
                return;
            }
        }

        GameObject pillarObject = GameObject.Find("lzy_Pillar_" + nameKey);
        if (pillarObject != null)
        {
            lzy_Pillar pillar = pillarObject.GetComponent<lzy_Pillar>();
            if (pillar == null)
            {
                pillar = pillarObject.AddComponent<lzy_Pillar>();
            }

            pillar.pillarIndex = index;
            lzy_pillars[index] = pillar;
        }
    }

    private void FillDiskPrefab(int index, string prefabName)
    {
        if (lzy_diskPrefabs[index] != null)
        {
            return;
        }

        GameObject sceneObject = GameObject.Find(prefabName);
        if (sceneObject != null)
        {
            lzy_diskPrefabs[index] = sceneObject;
        }
    }

    private void ClearExistingDisks()
    {
        lzy_Disk[] disks = FindObjectsOfType<lzy_Disk>();
        foreach (lzy_Disk disk in disks)
        {
            Destroy(disk.gameObject);
        }
    }

    private void CreateInitialDisks()
    {
        if (lzy_diskPrefabs == null || lzy_diskPrefabs.Length < 3 || lzy_pillars == null || lzy_pillars.Length < 3 || lzy_pillars[0] == null)
        {
            Debug.LogError("Please assign three pillars and three disk prefabs to lzy_GameManager.");
            return;
        }

        for (int i = 0; i < 3; i++)
        {
            if (lzy_diskPrefabs[i] == null)
            {
                Debug.LogError("Missing disk prefab at index " + i + ".");
                return;
            }
        }

        for (int i = 0; i < lzy_diskPrefabs.Length; i++)
        {
            int sizeLevel = i + 1;
            GameObject diskPrefab = lzy_diskPrefabs[i];
            GameObject diskObject = Instantiate(diskPrefab, GetDiskPosition(0, i), Quaternion.identity);
            diskObject.name = diskPrefab.name;
            diskObject.SetActive(true);

            lzy_Disk disk = diskObject.GetComponent<lzy_Disk>();
            if (disk == null)
            {
                disk = diskObject.AddComponent<lzy_Disk>();
            }

            disk.Init(sizeLevel, this);
            pillarDisks[0].Add(disk);

            if (diskPrefab.scene.IsValid() && diskPrefab.scene.isLoaded)
            {
                diskPrefab.SetActive(false);
            }
        }
    }

    private void SelectTopDisk(int pillarIndex)
    {
        lzy_Disk topDisk = GetTopDisk(pillarIndex);
        if (topDisk == null)
        {
            return;
        }

        ClearSelection();
        selectedDisk = topDisk;
        selectedPillarIndex = pillarIndex;
        selectedDisk.SetSelected(true);
    }

    private bool TryMoveSelectedDisk(int targetPillarIndex)
    {
        lzy_Disk targetTopDisk = GetTopDisk(targetPillarIndex);
        if (targetTopDisk != null && targetTopDisk.SizeLevel >= selectedDisk.SizeLevel)
        {
            Debug.Log("Invalid move: a large disk cannot be placed on a small disk.");
            return false;
        }

        pillarDisks[selectedPillarIndex].Remove(selectedDisk);
        pillarDisks[targetPillarIndex].Add(selectedDisk);
        stepCount++;
        UpdateUI();
        PlayMoveSound();

        Vector3 targetPosition = GetDiskPosition(targetPillarIndex, pillarDisks[targetPillarIndex].Count - 1);
        StartCoroutine(MoveDisk(selectedDisk, targetPosition));

        ClearSelection();
        CheckWin();
        return true;
    }

    private void ReturnSelectedDisk()
    {
        if (selectedDisk == null || selectedPillarIndex < 0)
        {
            ClearSelection();
            return;
        }

        lzy_Disk disk = selectedDisk;
        Vector3 targetPosition = GetDiskPosition(selectedPillarIndex, pillarDisks[selectedPillarIndex].Count - 1);
        ClearSelection();
        StartCoroutine(ReturnDisk(disk, targetPosition));
    }

    private IEnumerator MoveDisk(lzy_Disk disk, Vector3 targetPosition)
    {
        isMoving = true;

        Vector3 startPosition = disk.transform.position;
        Vector3 upPosition = new Vector3(startPosition.x, lzy_moveHeight, startPosition.z);
        Vector3 acrossPosition = new Vector3(targetPosition.x, lzy_moveHeight, targetPosition.z);

        yield return MoveTo(disk.transform, upPosition);
        yield return MoveTo(disk.transform, acrossPosition);
        yield return MoveTo(disk.transform, targetPosition);

        isMoving = false;
    }

    private IEnumerator ReturnDisk(lzy_Disk disk, Vector3 targetPosition)
    {
        isMoving = true;
        yield return MoveTo(disk.transform, targetPosition);
        isMoving = false;
    }

    private IEnumerator MoveTo(Transform target, Vector3 position)
    {
        while (Vector3.Distance(target.position, position) > 0.01f)
        {
            target.position = Vector3.MoveTowards(target.position, position, lzy_moveSpeed * Time.deltaTime);
            yield return null;
        }

        target.position = position;
    }

    private Vector3 GetDiskPosition(int pillarIndex, int stackIndex)
    {
        Vector3 pillarPosition = lzy_pillars[pillarIndex].transform.position;
        float baseY = 0.1f;
        return new Vector3(pillarPosition.x, baseY + stackIndex * lzy_diskHeight, pillarPosition.z);
    }

    private Vector3 GetMousePointOnPlane(Vector3 mousePosition, float yPosition, Vector3 fallback)
    {
        Camera camera = Camera.main;
        if (camera == null)
        {
            return fallback;
        }

        Ray ray = camera.ScreenPointToRay(mousePosition);
        Plane dragPlane = new Plane(Vector3.up, new Vector3(0f, yPosition, 0f));
        float distance;
        if (dragPlane.Raycast(ray, out distance))
        {
            Vector3 point = ray.GetPoint(distance);
            return new Vector3(point.x, yPosition, point.z);
        }

        return fallback;
    }

    private int FindNearestPillar(Vector3 diskPosition)
    {
        int nearestIndex = -1;
        float nearestDistance = float.MaxValue;

        for (int i = 0; i < lzy_pillars.Length; i++)
        {
            if (lzy_pillars[i] == null)
            {
                continue;
            }

            Vector3 pillarPosition = lzy_pillars[i].transform.position;
            float distance = Vector2.Distance(new Vector2(diskPosition.x, diskPosition.z), new Vector2(pillarPosition.x, pillarPosition.z));
            if (distance < nearestDistance)
            {
                nearestDistance = distance;
                nearestIndex = i;
            }
        }

        return nearestDistance <= lzy_dropRadius ? nearestIndex : -1;
    }

    private lzy_Disk GetTopDisk(int pillarIndex)
    {
        if (pillarDisks[pillarIndex].Count == 0)
        {
            return null;
        }

        return pillarDisks[pillarIndex][pillarDisks[pillarIndex].Count - 1];
    }

    private int FindDiskPillar(lzy_Disk disk)
    {
        for (int i = 0; i < pillarDisks.Length; i++)
        {
            if (pillarDisks[i].Contains(disk))
            {
                return i;
            }
        }

        return -1;
    }

    private void ClearSelection()
    {
        if (selectedDisk != null)
        {
            selectedDisk.SetSelected(false);
        }

        selectedDisk = null;
        selectedPillarIndex = -1;
    }

    private void CheckWin()
    {
        if (pillarDisks[2].Count == 3)
        {
            isWin = true;
            PlayWinSound();
            UpdateUI();
        }
    }

    private void UpdateUI()
    {
        if (lzy_stepText != null)
        {
            lzy_stepText.text = "Steps: " + stepCount;
        }

        if (lzy_winText != null)
        {
            lzy_winText.text = isWin ? "You Win!" : "";
        }
    }

    private void PlayMoveSound()
    {
        if (audioSource != null && lzy_moveClip != null)
        {
            audioSource.PlayOneShot(lzy_moveClip);
        }
    }

    private void PlayWinSound()
    {
        if (audioSource != null && lzy_winClip != null)
        {
            audioSource.PlayOneShot(lzy_winClip);
        }
    }

    private AudioClip CreateToneClip(string clipName, float frequency, float duration, float volume)
    {
        const int sampleRate = 44100;
        int sampleCount = Mathf.CeilToInt(sampleRate * duration);
        float[] samples = new float[sampleCount];

        for (int i = 0; i < sampleCount; i++)
        {
            float time = i / (float)sampleRate;
            float fade = 1f - i / (float)sampleCount;
            samples[i] = Mathf.Sin(2f * Mathf.PI * frequency * time) * volume * fade;
        }

        AudioClip clip = AudioClip.Create(clipName, sampleCount, 1, sampleRate, false);
        clip.SetData(samples, 0);
        return clip;
    }

    private AudioClip CreateWinClip()
    {
        const int sampleRate = 44100;
        float[] notes = { 523.25f, 659.25f, 783.99f };
        float noteDuration = 0.16f;
        int noteSampleCount = Mathf.CeilToInt(sampleRate * noteDuration);
        float[] samples = new float[noteSampleCount * notes.Length];

        for (int noteIndex = 0; noteIndex < notes.Length; noteIndex++)
        {
            for (int i = 0; i < noteSampleCount; i++)
            {
                int sampleIndex = noteIndex * noteSampleCount + i;
                float time = i / (float)sampleRate;
                float fade = 1f - i / (float)noteSampleCount;
                samples[sampleIndex] = Mathf.Sin(2f * Mathf.PI * notes[noteIndex] * time) * 0.35f * fade;
            }
        }

        AudioClip clip = AudioClip.Create("WinTone", samples.Length, 1, sampleRate, false);
        clip.SetData(samples, 0);
        return clip;
    }
}
