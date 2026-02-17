/*******************************************************************************
The content of this file includes portions of the AUDIOKINETIC Wwise Technology
released in source code form as part of the SDK installer package.

Commercial License Usage

Licensees holding valid commercial licenses to the AUDIOKINETIC Wwise Technology
may use this file in accordance with the end user license agreement provided 
with the software or, alternatively, in accordance with the terms contained in a
written agreement between you and Audiokinetic Inc.

Apache License Usage

Alternatively, this file may be used under the Apache License, Version 2.0 (the 
"Apache License"); you may not use this file except in compliance with the 
Apache License. You may obtain a copy of the Apache License at 
http://www.apache.org/licenses/LICENSE-2.0.

Unless required by applicable law or agreed to in writing, software distributed
under the Apache License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES
OR CONDITIONS OF ANY KIND, either express or implied. See the Apache License for
the specific language governing permissions and limitations under the License.
*******************************************************************************/

using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class BasicAnimNotify_SpawnProjectile : StateMachineBehaviour
{
    [SerializeField]
    GameObject _projectile;
    
    // OnStateEnter is called when a transition starts and the state machine starts to evaluate this state
    override public void OnStateEnter(Animator animator, AnimatorStateInfo stateInfo, int layerIndex)
    {
        GameObject projectile = GameObject.Instantiate<GameObject>(_projectile);
        Vector3 spawnPoint = animator.gameObject.transform.position + 0.2f * animator.transform.forward;
        spawnPoint.y -= 0.7f;
        projectile.transform.position = spawnPoint;
#if UNITY_6000_0_OR_NEWER
        projectile.GetComponent<Rigidbody>().linearVelocity = animator.transform.forward * 10;
#else
        projectile.GetComponent<Rigidbody>().velocity = animator.transform.forward * 10;
#endif
    }
}
