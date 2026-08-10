using UnityEngine;

public class lzy_Disk : MonoBehaviour
{
    public int lzy_sizeLevel = 1;

    private Renderer diskRenderer;
    private Color originalColor;
    private lzy_GameManager gameManager;
    private Vector3 mouseDownPosition;
    private bool dragPrepared;
    private bool isDragging;

    private const float DragStartDistance = 8f;

    public int SizeLevel
    {
        get { return lzy_sizeLevel; }
    }

    private void Awake()
    {
        diskRenderer = GetComponent<Renderer>();
        if (diskRenderer != null)
        {
            originalColor = diskRenderer.material.color;
        }
    }

    public void Init(int sizeLevel, lzy_GameManager manager)
    {
        lzy_sizeLevel = sizeLevel;
        gameManager = manager;
    }

    public void SetSelected(bool selected)
    {
        if (diskRenderer == null)
        {
            return;
        }

        diskRenderer.material.color = selected ? Color.Lerp(originalColor, Color.white, 0.35f) : originalColor;
    }

    private void OnMouseDown()
    {
        if (gameManager == null)
        {
            gameManager = FindObjectOfType<lzy_GameManager>();
        }

        mouseDownPosition = Input.mousePosition;
        isDragging = false;
        dragPrepared = gameManager != null && gameManager.PrepareDiskDrag(this, Input.mousePosition);
    }

    private void OnMouseDrag()
    {
        if (!dragPrepared || gameManager == null)
        {
            return;
        }

        if (!isDragging && Vector3.Distance(Input.mousePosition, mouseDownPosition) > DragStartDistance)
        {
            isDragging = true;
        }

        if (isDragging)
        {
            gameManager.DragDisk(this, Input.mousePosition);
        }
    }

    private void OnMouseUp()
    {
        if (gameManager != null)
        {
            if (dragPrepared && isDragging)
            {
                gameManager.FinishDiskDrag(this);
            }
            else
            {
                gameManager.SelectDisk(this);
            }
        }

        dragPrepared = false;
        isDragging = false;
    }
}
