using UnityEngine;

public class lzy_Pillar : MonoBehaviour
{
    public int pillarIndex;

    private lzy_GameManager gameManager;

    private void Start()
    {
        gameManager = FindObjectOfType<lzy_GameManager>();
    }

    private void OnMouseDown()
    {
        if (gameManager == null)
        {
            gameManager = FindObjectOfType<lzy_GameManager>();
        }

        if (gameManager != null)
        {
            gameManager.SelectPillar(pillarIndex);
        }
    }
}
